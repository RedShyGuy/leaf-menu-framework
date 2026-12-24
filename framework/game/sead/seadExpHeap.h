#pragma once

#include <new>

#include "types.h"
#include "sead/seadHeap.h"

namespace sead {
// A heap of blocks of any size: a list of the free blocks (sorted by address, merged with their neighbours) and a
// list of the used blocks, each with a header in front of its memory.
class ExpHeap : public ::sead::Heap
{
public:
    ExpHeap() = delete; // (the class is larger, only what is used is here)
};
} // namespace sead
