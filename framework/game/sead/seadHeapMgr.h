#pragma once

#include "types.h"
#include "sead/hostio/seadNode.h"

namespace sead {
class Heap;

// The root heaps (made in the arena) and the current heap of each thread.
class HeapMgr : public ::sead::hostio::Node
{
public:
    HeapMgr() = delete; // (the class is larger, only what is used is here)
    // makes heap the current heap of the thread; the heap before
    Heap* setCurrentHeap_(Heap* heap);
    Heap* getCurrentHeap() const;

    static HeapMgr* s_pInstance;
};

// Makes heap the current heap for its lifetime.
class ScopedCurrentHeapSetter
{
public:
    explicit ScopedCurrentHeapSetter(Heap* heap)
    {
        if (heap != NULL) {
            mPrevHeap = HeapMgr::s_pInstance->setCurrentHeap_(heap);
        } else {
            mPrevHeap = reinterpret_cast<Heap*>(1);
        }
    }
    ~ScopedCurrentHeapSetter()
    {
        if (mPrevHeap != reinterpret_cast<Heap*>(1)) {
            HeapMgr::s_pInstance->setCurrentHeap_(mPrevHeap);
        }
    }

private:
    Heap* mPrevHeap;
};
} // namespace sead
