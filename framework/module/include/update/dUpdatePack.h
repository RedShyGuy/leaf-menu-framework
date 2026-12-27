#pragma once

#include "types.h"
#include "update/dUpdate.h"

namespace leaf {
namespace update {
// The title ID of this version of the game, as text (tools/module.py)
extern "C" const char LeafTitleId[17];

// The start of the file of a release with all files for one version of the game (tools/update.py):
//
//     PackHeader | fileNum * PackFile | signature | the files, one after the other
//
// The signature is that of the header and the list, and the list has the hashes of the files. So nobody but the owner of the
// private key can make an update, whoever controls the network or the repository.
struct PackHeader
{
    static const u32 MAGIC = 0x5046454C; // "LEFP"
    static const u32 FORMAT = 1;
    static const u32 TITLE_ID_LENGTH = 16;

    u32 magic;
    u32 format;
    char version[VERSION_SIZE];
    char titleId[TITLE_ID_LENGTH];
    u32 fileNum;
    u32 dataSize; // of all files
};
ASSERT_SIZE(PackHeader, 0x30);

struct PackFile
{
    static const u32 PATH_SIZE = 92;
    static const u32 HASH_SIZE = 32;

    char path[PATH_SIZE]; // in luma/titles/<title ID>, e.g. "romfs/ModuleLeafMenu.cro"
    u32 size;
    u8 hash[HASH_SIZE]; // SHA-256
};
ASSERT_SIZE(PackFile, 0x80);

struct Pack
{
    static const u32 FILE_MAX = 64;

    // what comes behind the header
    u32 GetListSize() const { return header.fileNum * sizeof(PackFile); }
    // (before the list is read)
    bool IsHeaderValid(const char* installedVersion) const;
    // the signature fits to the header and the list, and the list makes sense
    bool IsSigned(const u8 (&signature)[Source::KEY_SIZE], const u8 (&key)[Source::KEY_SIZE]) const;

    PackHeader header;
    PackFile files[FILE_MAX];
};

// "1.2.3": whether version is newer than other (false when one of them is no version)
bool IsNewer(const char* version, const char* other);
} // namespace update
} // namespace leaf
