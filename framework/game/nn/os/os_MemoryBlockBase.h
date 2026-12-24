#pragma once

#include "types.h"

namespace nn::os {
// A range of the normal memory that belongs to its owner. The blocks form a ring, so the object has to stay where it is.
class MemoryBlockBase
{
public:
    MemoryBlockBase() : mNext(0), mPrev(0), mAddress(0), mSize(0), mIsReadOnly(false) {}

    uptr GetAddress() const { return mAddress; }

protected:
    MemoryBlockBase* mNext;     // 0x00 (to lower addresses)
    MemoryBlockBase* mPrev;     // 0x04 (to higher addresses)
    uptr mAddress;              // 0x08, 0 while the block is not set up
    size_t mSize;               // 0x0C
    bool mIsReadOnly;           // 0x10
};
ASSERT_SIZE(MemoryBlockBase, 0x14);
} // namespace nn::os
