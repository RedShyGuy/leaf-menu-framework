#pragma once

#include "types.h"
#include "sead/seadBufferedSafeStringBase.h"

namespace sead {
template <typename T> class SafeStringBase;

// A string with a buffer of N characters of its own (empty at first). The.
template <typename T, int N>
class FixedSafeStringBase : public BufferedSafeStringBase<T>
{
public:
    FixedSafeStringBase() : BufferedSafeStringBase<T>(mBuffer, N)
    {
        this->getMutableStringTop()[0] = SafeStringBase<T>::s_NullChar;
    }
    explicit FixedSafeStringBase(const SafeStringBase<T>& str) : BufferedSafeStringBase<T>(mBuffer, N)
    {
        this->copy(str);
    }
    virtual ~FixedSafeStringBase() {}

    T mBuffer[N]; // 0x0C
};
} // namespace sead
