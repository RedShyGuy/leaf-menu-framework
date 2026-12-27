#include "update/dUpdatePack.h"

#include "bearssl.h"

namespace leaf {
namespace update {
namespace {
const u32 VERSION_PARTS = 3;
const u32 VERSION_PART_MAX = 999;

// the parts one behind the other (-1: no version)
s32 ToNumber(const char* version)
{
    s32 number = 0;
    for (u32 i = 0; i < VERSION_PARTS; i++) {
        s32 part = 0;
        const char* begin = version;
        while (*version >= '0' && *version <= '9' && part <= static_cast<s32>(VERSION_PART_MAX)) {
            part = part * 10 + (*version++ - '0');
        }
        const char end = i == VERSION_PARTS - 1 ? 0 : '.';
        if (version == begin || part > static_cast<s32>(VERSION_PART_MAX) || *version != end) {
            return -1;
        }
        version++;
        number = number * (VERSION_PART_MAX + 1) + part;
    }
    return number;
}

bool IsText(const char* text, u32 size)
{
    for (u32 i = 0; i < size; i++) {
        if (text[i] == 0) {
            return i != 0;
        }
    }
    return false;
}

// a relative path that stays in its folder
bool IsPathValid(const PackFile& file)
{
    if (!IsText(file.path, PackFile::PATH_SIZE) || file.path[0] == '/') {
        return false;
    }
    for (const char* c = file.path; *c != 0; c++) {
        const bool isLetter = (*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') || (*c >= '0' && *c <= '9');
        if (!isLetter && *c != '_' && *c != '-' && *c != '/' && *c != '.') {
            return false;
        }
        if (*c == '.' && c[1] == '.') {
            return false;
        }
    }
    return true;
}
} // namespace

bool IsNewer(const char* version, const char* other)
{
    const s32 number = ToNumber(version);
    const s32 otherNumber = ToNumber(other);
    return number >= 0 && otherNumber >= 0 && number > otherNumber;
}

bool Pack::IsHeaderValid(const char* installedVersion) const
{
    return header.magic == PackHeader::MAGIC && header.format == PackHeader::FORMAT && header.fileNum != 0 &&
           header.fileNum <= FILE_MAX && std::memcmp(header.titleId, LeafTitleId, PackHeader::TITLE_ID_LENGTH) == 0 &&
           IsText(header.version, VERSION_SIZE) && IsNewer(header.version, installedVersion);
}

bool Pack::IsSigned(const u8 (&signature)[Source::KEY_SIZE], const u8 (&key)[Source::KEY_SIZE]) const
{
    u8 exponent[] = {1, 0, 1};
    br_rsa_public_key publicKey;
    publicKey.n = const_cast<u8*>(key);
    publicKey.nlen = sizeof(key);
    publicKey.e = exponent;
    publicKey.elen = sizeof(exponent);
    u8 signedHash[br_sha256_SIZE];
    if (br_rsa_i31_pkcs1_vrfy(signature, sizeof(signature), BR_HASH_OID_SHA256, sizeof(signedHash), &publicKey, signedHash) ==
        0) {
        return false;
    }
    br_sha256_context context;
    br_sha256_init(&context);
    br_sha256_update(&context, &header, sizeof(header));
    br_sha256_update(&context, files, GetListSize());
    u8 hash[br_sha256_SIZE];
    br_sha256_out(&context, hash);
    if (std::memcmp(hash, signedHash, sizeof(hash)) != 0) {
        return false;
    }
    u32 rest = header.dataSize;
    for (u32 i = 0; i < header.fileNum; i++) {
        if (!IsPathValid(files[i]) || files[i].size > rest) {
            return false;
        }
        rest -= files[i].size;
    }
    return rest == 0;
}
} // namespace update
} // namespace leaf
