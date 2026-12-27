#pragma once

#include "nn/Result.h"
#include "types.h"

namespace nn::fslow {
// a path without the name of its archive
struct LowPath
{
    static const s32 TYPE_WCHAR = 4;

    s32 type;
    const wchar_t* text;
    size_t size; // in bytes, with the end
};
} // namespace nn::fslow

namespace nn::fs::CTR::MPCore::detail {
// An archive of the file server, e.g. the SD card. (only what UserFileSystem does not have)
class FileServerArchive
{
public:
    FileServerArchive() = delete;
    virtual void FUN_003486d4(); // OpenFile
    virtual void FUN_0034811c(); // OpenDirectory
    virtual nn::Result DeleteFile(const nn::fslow::LowPath& path);
    // (fails when there is already a file)
    virtual nn::Result RenameFile(const nn::fslow::LowPath& from, const nn::fslow::LowPath& to);
};
// the archive that is mounted with the name in the path "name:/..." (NULL: none)
FileServerArchive* FindArchive(const wchar_t* path);
} // namespace nn::fs::CTR::MPCore::detail
