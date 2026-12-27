#pragma once

#include "types.h"

namespace sead {
class FileHandle;

// a device that files are loaded from, mounted under a drive name
class FileDevice
{
public:
    enum SeekOrigin
    {
        SEEK_ORIGIN_BEGIN = 0,
        SEEK_ORIGIN_CURRENT = 1,
        SEEK_ORIGIN_END = 2,
    };

    FileDevice() = delete; // (the class is larger, only what is used is here)
    bool trySeek(FileHandle* handle, s32 offset, SeekOrigin origin);
};
} // namespace sead
