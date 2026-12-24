#pragma once

#include "types.h"
#include "sead/seadFileHandle.h"

namespace sead {
class FileDevice;
} // namespace sead

namespace ssys::ma {
// function and
class File
{
public:
    File() : m_pDevice(NULL) {}
    ~File() {}

    sead::FileHandle m_Handle;     // 0x00
    sead::FileDevice* m_pDevice;   // 0x30
};
ASSERT_SIZE(File, 0x34);
} // namespace ssys::ma
