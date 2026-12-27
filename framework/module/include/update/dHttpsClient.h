#pragma once

#include "types.h"
#include "bearssl.h"

namespace leaf {
namespace update {
// Downloads from GitHub: HTTP/1.1 over TLS 1.2 (BearSSL, because the ssl service of the console only knows TLS 1.1) over
// the sockets of the game. One request at a time, each with a connection of its own. Everything blocks, so it runs in a
// thread (dUpdate.cpp).
//
// The certificate of the server is NOT checked: the console has neither the new root certificates nor a clock that can be
// trusted. So nothing that comes from here can be trusted before its signature is checked (dUpdatePack.h).
class HttpsClient
{
public:
    static const u32 URL_SIZE = 2048; // (the addresses of the files of a release have about 1000 letters)

    // isCancelled: when it becomes true, everything fails soon
    // (the memory has to be 0)
    void Initialize(const volatile bool* isCancelled) { m_pIsCancelled = isCancelled; }
    // Connects to the internet and takes the sockets, which the game can only use again after Close.
    bool Open();
    void Close();

    // Where a page leads to ("Location"), NULL: nowhere. Valid until the next request.
    const char* FindRedirect(const char* url);
    // Starts the download of a file, also over redirects. Then GetSize bytes can be read.
    bool Get(const char* url);
    u32 GetSize() const { return m_ContentSize; }
    // size bytes; false: not all of them came
    bool Read(void* buffer, u32 size);

private:
    static const u32 SEED_SIZE = 32;
    static const u32 REQUEST_MAX = 6; // (each needs new random numbers)
    static const u32 HOST_SIZE = 64;

    // Reads the key of the first certificate, without a check
    struct KeyReader
    {
        const br_x509_class* type;
        br_x509_decoder_context decoder;
        s32 count;
    };
    static const br_x509_class KEY_READER;

    // sends a request for m_Url and reads the head of the answer; its redirect is m_Url then
    bool Request(const char* method);
    bool ReadHead();
    // a line without its end; what does not fit is left out
    bool ReadLine();
    bool Connect(const char* host);
    void Disconnect();
    void BeginTls(const char* host);
    bool Write(const char* text);
    // waits until the socket is ready
    bool Wait(s32 events);
    static int Receive(void* self, unsigned char* buffer, size_t size);
    static int Send(void* self, const unsigned char* data, size_t size);

    const volatile bool* m_pIsCancelled;
    s32 m_Socket;
    bool m_IsConnected;
    bool m_IsRedirect;
    s32 m_Status;      // of HTTP
    u32 m_ContentSize;
    u32 m_RequestNum;
    char m_Url[URL_SIZE];
    char m_Line[URL_SIZE];
    u8 m_Seeds[REQUEST_MAX][SEED_SIZE];
    br_ssl_client_context m_Client;
    br_sslio_context m_Io;
    KeyReader m_KeyReader;
    u8 m_Input[BR_SSL_BUFSIZE_INPUT];
    u8 m_Output[1024 + BR_SSL_BUFSIZE_OUTPUT - 16384];
};
} // namespace update
} // namespace leaf
