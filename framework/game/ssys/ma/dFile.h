#pragma once

#include "types.h"
#include "sead/seadFileHandle.h"

namespace sead {
class FileDevice;
template <typename T> class SafeStringBase;
} // namespace sead

namespace ssys::ma {
// a file that is read in parts
class File
{
public:
    File() : m_pDevice(NULL) {}
    ~File() {}
    // false if it fails or a file is open
    bool Open(const sead::SafeStringBase<char>& path);
    // the bytes that were read
    u32 Read(u8* buffer, u32 size);

    sead::FileHandle m_Handle;     // 0x00
    sead::FileDevice* m_pDevice;   // 0x30
};
ASSERT_SIZE(File, 0x34);
} // namespace ssys::ma
