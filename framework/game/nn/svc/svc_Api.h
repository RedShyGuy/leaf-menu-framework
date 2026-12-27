#pragma once

#include "nn/Result.h"
#include "types.h"

namespace nn {
namespace svc {
// a part of the memory with the same state
struct MemoryInfo
{
    uptr baseAddress; // 0x0
    u32 size;         // 0x4
    u32 permission;   // 0x8 1: it can be read
    u32 state;        // 0xC 0: there is nothing
};
struct PageInfo
{
    u32 flags;
};

nn::Result QueryMemory(MemoryInfo* info, PageInfo* page, uptr address);
} // namespace svc
} // namespace nn
