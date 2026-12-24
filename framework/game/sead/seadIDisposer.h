#pragma once

#include "types.h"

namespace sead {
class Heap;

// An object that a heap destroys with it: the constructor registers the object with a heap (by
// HeapNullOption the heap that contains the object or the current one), the destructor takes it out
// again. The member and enum.
class IDisposer
{
public:
    // which heap the object registers with when none is given
    enum HeapNullOption
    {
        HEAP_NULL_OPTION_DEFAULT = 0,            // the same as FIND_CONTAIN_HEAP in this build
        HEAP_NULL_OPTION_FIND_CONTAIN_HEAP = 1, // the heap that contains the object
        HEAP_NULL_OPTION_NONE = 2,              // no heap
        HEAP_NULL_OPTION_CURRENT_HEAP = 3,      // the current heap of the thread
    };

    IDisposer();
    IDisposer(Heap* disposerHeap, HeapNullOption option);
    virtual ~IDisposer();

    Heap* mDisposerHeap;      // 0x04
    alignas(4) u8 mListNode[0x8];       // 0x08, in the disposer list of the heap, ListNode
};
ASSERT_SIZE(IDisposer, 0x10);
} // namespace sead
