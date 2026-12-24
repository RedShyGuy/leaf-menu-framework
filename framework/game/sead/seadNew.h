#pragma once

#include <new>

#include "types.h"

namespace sead {
class Heap;
} // namespace sead

// The new and delete operators of the game: new (heap, alignment) T. The delete operators look for the heap that holds the
// memory.
void* operator new(size_t size, sead::Heap* heap, int alignment);
void* operator new[](size_t size, sead::Heap* heap, int alignment);
void* operator new(size_t size, sead::Heap* heap, int alignment, const std::nothrow_t&);
// (inline: an array on a heap calls the scalar operator)
inline void* operator new[](size_t size, sead::Heap* heap, int alignment, const std::nothrow_t& tag)
{
    return operator new(size, heap, alignment, tag);
}
void* operator new(size_t size);
void* operator new[](size_t size);
void* operator new(size_t size, const std::nothrow_t&);
void* operator new[](size_t size, const std::nothrow_t&);
void operator delete(void* p);
void operator delete[](void* p);
