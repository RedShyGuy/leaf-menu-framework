#pragma once

#include "types.h"
#include "nw/os/os_IAllocator.h"

namespace sead {
class Heap;
} // namespace sead

namespace ssys::ma {
// an nw allocator on a sead heap
class Allocator : public ::nw::os::IAllocator
{
public:
    Allocator() = delete; // (the class is larger, only what is used is here)
    sead::Heap* m_pHeap; // 0x4
};
} // namespace ssys::ma
