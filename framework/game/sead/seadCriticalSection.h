#pragma once

#include "types.h"
#include "sead/seadIDisposer.h"

namespace sead {
class Heap;

// A critical section that its heap destroys
class CriticalSection : public ::sead::IDisposer
{
public:
    CriticalSection();
    explicit CriticalSection(Heap* disposerHeap);
    virtual ~CriticalSection();
    void lock();
    void unlock();

    alignas(4) u8 mCriticalSection[0xC]; // 0x10, nn::os::CriticalSection
};
ASSERT_SIZE(CriticalSection, 0x1C);
} // namespace sead
