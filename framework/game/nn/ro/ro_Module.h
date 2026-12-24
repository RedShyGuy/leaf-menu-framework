#pragma once

#include "types.h"
#include "nn/Result.h"

namespace nn::ro {
// The sizes a module can be fixed to (by fix level), and the size of .data and .bss
struct SizeInfo
{
    size_t m_FixedSizes[4];         // 0x00, the ends of the module from fix level 0 on
    size_t m_BufferSize;            // 0x10, .data and .bss
};

// A module (CRO): the module image itself, with its header at 0x80 (the member names follow it).
class Module
{
public:
    Module() = delete; // (the class is larger, only what is used is here)
    // the sizes for Load (cro: the module file)
    static nn::Result GetSizeInfo(SizeInfo* info, const void* cro);
    // loads the module file cro; buffer gets .data and .bss (SizeInfo::m_BufferSize)
    static Module* Load(const void* cro, size_t croSize, void* buffer, size_t bufferSize, bool isAutoLink, u32 fixLevel, uptr crr);
    // the constructors of the global objects and OnLoad
    bool DoInitialize();
};
ASSERT_SIZE(SizeInfo, 0x14);
} // namespace nn::ro
