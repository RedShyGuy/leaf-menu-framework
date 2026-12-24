#pragma once

#include "types.h"

namespace nw::os {
// An allocator interface (no out-of-line functions of its own).
class IAllocator
{
public:
    IAllocator() {}
    virtual ~IAllocator() {} // slot 0x00 (0x04 deleting)
    // size bytes aligned to alignment
    virtual void* Alloc(size_t size, u8 alignment) = 0; // slot 0x08
    virtual void Free(void* p) = 0; // slot 0x0C
};
} // namespace nw::os
