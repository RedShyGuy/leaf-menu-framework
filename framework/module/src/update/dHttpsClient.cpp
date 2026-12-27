#include "update/dHttpsClient.h"

#include "net/dAcConnection.h"
#include "nn/socket/socket_Api.h"
#include "nn/ssl/ssl_Api.h"

namespace leaf {
namespace update {
namespace {
const char HTTPS[] = "https://";
const u32 HTTPS_LENGTH = sizeof(HTTPS) - 1;
const u16 PORT_BIG_ENDIAN = 0xBB01; // 443
const s32 STATUS_OK = 200;
const s32 STATUS_REDIRECT = 300;
const s32 STATUS_ERROR = 400;
// the longest pause of the server, and how often isCancelled is looked at meanwhile
const s32 WAIT_STEP = 250; // ms
const s32 WAIT_STEP_MAX = 40;
const u32 SIZE_MAX_DIGITS = 9;

// the value of a result, or an error below 0
s32 ToValue(nn::Result result, s32 value)
{
    return result.IsFailure() ? nn::socket::detail::ConvertErrorResult(result) : value;
}

s32 ToSmallSize(size_t size)
{
    return size < static_cast<size_t>(nn::socket::SMALL_SIZE_MAX) ? size : nn::socket::SMALL_SIZE_MAX;
}

// what is behind the name of a line of the head ("Name: value"), NULL: it is another line. name: in small letters
const char* FindValue(const char* line, const char* name)
{
    for (; *name != 0; line++, name++) {
        const char letter = *line >= 'A' && *line <= 'Z' ? *line - 'A' + 'a' : *line;
        if (letter != *name) {
            return NULL;
        }
    }
    if (*line++ != ':') {
        return NULL;
    }
    while (*line == ' ') {
        line++;
    }
    return line;
}

bool ReadNumber(const char* text, u32* number)
{
    u32 value = 0;
    u32 length = 0;
    while (*text >= '0' && *text <= '9') {
        value = value * 10 + (*text++ - '0');
        length++;
    }
    *number = value;
    return length > 0 && length <= SIZE_MAX_DIGITS;
}

void CopyText(char* to, const char* from, u32 size)
{
    u32 length = 0;
    while (from[length] != 0 && length < size - 1) {
        to[length] = from[length];
        length++;
    }
    to[length] = 0;
}
} // namespace

const br_x509_class HttpsClient::KEY_READER = {
    sizeof(KeyReader),
    // start_chain
    [](const br_x509_class** self, const char*) { reinterpret_cast<KeyReader*>(self)->count = 0; },
    // start_cert
    [](const br_x509_class** self, uint32_t) {
        KeyReader* reader = reinterpret_cast<KeyReader*>(self);
        if (reader->count == 0) {
            br_x509_decoder_init(&reader->decoder, NULL, NULL);
        }
    },
    // append
    [](const br_x509_class** self, const unsigned char* data, size_t size) {
        KeyReader* reader = reinterpret_cast<KeyReader*>(self);
        if (reader->count == 0) {
            br_x509_decoder_push(&reader->decoder, data, size);
        }
    },
    // end_cert
    [](const br_x509_class** self) { reinterpret_cast<KeyReader*>(self)->count++; },
    // end_chain
    [](const br_x509_class** self) -> unsigned {
        KeyReader* reader = reinterpret_cast<KeyReader*>(self);
        return reader->count == 0 ? BR_ERR_X509_EMPTY_CHAIN : br_x509_decoder_last_error(&reader->decoder);
    },
    // get_pkey
    [](const br_x509_class* const* self, unsigned* usages) -> const br_x509_pkey* {
        if (usages != NULL) {
            *usages = BR_KEYTYPE_KEYX | BR_KEYTYPE_SIGN;
        }
        return br_x509_decoder_get_pkey(&reinterpret_cast<KeyReader*>(const_cast<const br_x509_class**>(self))->decoder);
    },
};

bool HttpsClient::Open()
{
    u32 error = 0;
    if (net::AcConnection::s_pInstance == NULL || !net::AcConnection::Connect(&error)) {
        return false;
    }
    bool isOk = nn::ssl::Initialize().IsSuccess();
    if (isOk) {
        isOk = nn::ssl::detail::GenerateRandomBytes(m_Seeds[0], sizeof(m_Seeds)).IsSuccess();
        nn::ssl::Finalize();
    }
    using namespace nn::socket;
    if (!isOk || nn::socket::Initialize(reinterpret_cast<uptr>(s_Memory), MEMORY_SIZE, MEMORY_SIZE_FOR_BUFFERS, SESSION_MAX)
                     .IsFailure()) {
        net::AcConnection::Disconnect();
        return false;
    }
    return true;
}

void HttpsClient::Close()
{
    Disconnect();
    nn::socket::Finalize();
    net::AcConnection::Disconnect();
}

const char* HttpsClient::FindRedirect(const char* url)
{
    CopyText(m_Url, url, URL_SIZE);
    const bool isOk = Request("HEAD");
    Disconnect();
    return isOk && m_IsRedirect ? m_Url : NULL;
}

bool HttpsClient::Get(const char* url)
{
    CopyText(m_Url, url, URL_SIZE);
    while (Request("GET")) {
        if (m_Status == STATUS_OK) {
            return m_ContentSize != 0;
        }
        if (!m_IsRedirect) {
            break;
        }
    }
    return false;
}

bool HttpsClient::Read(void* buffer, u32 size)
{
    return br_sslio_read_all(&m_Io, buffer, size) == 0;
}

bool HttpsClient::Request(const char* method)
{
    Disconnect();
    if (m_RequestNum == REQUEST_MAX || std::memcmp(m_Url, HTTPS, HTTPS_LENGTH) != 0) {
        return false;
    }
    const char* host = m_Url + HTTPS_LENGTH;
    u32 hostLength = 0;
    while (host[hostLength] != '/') {
        if (host[hostLength] == 0 || hostLength == HOST_SIZE - 1) {
            return false;
        }
        hostLength++;
    }
    char hostName[HOST_SIZE];
    CopyText(hostName, host, hostLength + 1);
    if (!Connect(hostName)) {
        return false;
    }
    BeginTls(hostName);
    const bool isSent = Write(method) && Write(" ") && Write(host + hostLength) && Write(" HTTP/1.1\r\nHost: ") &&
                        Write(hostName) && Write("\r\nUser-Agent: leaf-menu\r\nConnection: close\r\n\r\n") && br_sslio_flush(&m_Io) == 0;
    return isSent && ReadHead();
}

bool HttpsClient::ReadHead()
{
    // ("HTTP/1.1 200 OK")
    u32 status = 0;
    if (!ReadLine() || std::memcmp(m_Line, "HTTP/1.", 7) != 0 || !ReadNumber(m_Line + 9, &status)) {
        return false;
    }
    m_Status = status;
    m_ContentSize = 0;
    m_IsRedirect = false;
    while (ReadLine()) {
        if (m_Line[0] == 0) {
            return true;
        }
        const char* value = FindValue(m_Line, "content-length");
        if (value != NULL && !ReadNumber(value, &m_ContentSize)) {
            return false;
        }
        value = FindValue(m_Line, "location");
        if (value != NULL && m_Status >= STATUS_REDIRECT && m_Status < STATUS_ERROR) {
            CopyText(m_Url, value, URL_SIZE);
            m_IsRedirect = true;
        }
    }
    return false;
}

bool HttpsClient::ReadLine()
{
    u32 length = 0;
    while (true) {
        char letter;
        if (!Read(&letter, 1)) {
            return false;
        }
        if (letter == '\n') {
            m_Line[length] = 0;
            return true;
        }
        if (letter != '\r' && length < URL_SIZE - 1) {
            m_Line[length++] = letter;
        }
    }
}

bool HttpsClient::Connect(const char* host)
{
    using namespace nn::socket;
    const HostEnt* entry = GetHostByName(host);
    if (entry == NULL || entry->addresses == NULL || entry->addresses[0] == NULL) {
        return false;
    }
    SockAddrIn address = {sizeof(SockAddrIn), AF_INET, PORT_BIG_ENDIAN, {}};
    std::memcpy(address.address, entry->addresses[0], sizeof(address.address));
    s32 value = 0;
    m_Socket = ToValue(detail::Socket(&value, AF_INET, SOCK_STREAM, 0), value);
    if (m_Socket < 0) {
        return false;
    }
    m_IsConnected = true;
    // (it goes on in the background, so it can be cancelled; when it fails, the first Send does too)
    detail::Fcntl(&value, m_Socket, FCNTL_SET_FLAGS, FLAG_NON_BLOCK);
    detail::Connect(&value, m_Socket, reinterpret_cast<const u8*>(&address), sizeof(address));
    const bool isReady = Wait(POLL_OUT);
    detail::Fcntl(&value, m_Socket, FCNTL_SET_FLAGS, 0);
    return isReady;
}

void HttpsClient::Disconnect()
{
    if (m_IsConnected) {
        s32 value = 0;
        nn::socket::detail::Close(&value, m_Socket);
        m_IsConnected = false;
    }
}

void HttpsClient::BeginTls(const char* host)
{
    // (only what is set here is linked)
    static const u16 SUITES[] = {BR_TLS_ECDHE_RSA_WITH_CHACHA20_POLY1305_SHA256};
    br_ssl_engine_context* engine = &m_Client.eng;
    br_ssl_client_zero(&m_Client);
    br_ssl_engine_set_versions(engine, BR_TLS12, BR_TLS12);
    br_ssl_engine_set_suites(engine, SUITES, sizeof(SUITES) / sizeof(SUITES[0]));
    br_ssl_engine_set_rsavrfy(engine, &br_rsa_i31_pkcs1_vrfy);
    br_ssl_engine_set_ec(engine, &br_ec_c25519_m31);
    br_ssl_engine_set_hash(engine, br_sha256_ID, &br_sha256_vtable);
    br_ssl_engine_set_prf_sha256(engine, &br_tls12_sha256_prf);
    br_ssl_engine_set_chapol(engine, &br_sslrec_in_chapol_vtable, &br_sslrec_out_chapol_vtable);
    br_ssl_engine_set_chacha20(engine, &br_chacha20_ct_run);
    br_ssl_engine_set_poly1305(engine, &br_poly1305_ctmul32_run);
    m_KeyReader.type = &KEY_READER;
    br_ssl_engine_set_x509(engine, &m_KeyReader.type);
    br_ssl_engine_set_buffers_bidi(engine, m_Input, sizeof(m_Input), m_Output, sizeof(m_Output));
    br_ssl_engine_inject_entropy(engine, m_Seeds[m_RequestNum++], SEED_SIZE);
    // (an error shows when something is sent)
    br_ssl_client_reset(&m_Client, host, 0);
    br_sslio_init(&m_Io, engine, Receive, this, Send, this);
}

bool HttpsClient::Write(const char* text)
{
    return br_sslio_write_all(&m_Io, text, strlen(text)) == 0;
}

bool HttpsClient::Wait(s32 events)
{
    using namespace nn::socket;
    for (s32 i = 0; i < WAIT_STEP_MAX && !*m_pIsCancelled; i++) {
        PollFd poll = {m_Socket, events, 0};
        s32 value = 0;
        value = ToValue(detail::Poll(&value, &poll, 1, WAIT_STEP), value);
        if (value != 0) {
            return value > 0;
        }
    }
    return false;
}

int HttpsClient::Receive(void* self, unsigned char* buffer, size_t size)
{
    HttpsClient* client = static_cast<HttpsClient*>(self);
    if (!client->Wait(nn::socket::POLL_IN)) {
        return -1;
    }
    s32 value = 0;
    const nn::Result result =
        nn::socket::detail::RecvFromSmall(&value, client->m_Socket, buffer, ToSmallSize(size), 0, NULL, 0);
    value = ToValue(result, value);
    return value > 0 ? value : -1;
}

int HttpsClient::Send(void* self, const unsigned char* data, size_t size)
{
    HttpsClient* client = static_cast<HttpsClient*>(self);
    if (!client->Wait(nn::socket::POLL_OUT)) {
        return -1;
    }
    s32 value = 0;
    const nn::Result result =
        nn::socket::detail::SendToSmall(&value, client->m_Socket, data, ToSmallSize(size), 0, NULL, 0);
    value = ToValue(result, value);
    return value > 0 ? value : -1;
}
} // namespace update
} // namespace leaf
