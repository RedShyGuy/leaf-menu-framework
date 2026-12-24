#pragma once

#include "types.h"
#include "sead/seadFixedSafeStringBase.h"

namespace sead {
template <typename T> class SafeStringBase;

// A string of up to N - 1 characters with its own buffer.
template <int N>
class FixedSafeString : public FixedSafeStringBase<char, N>
{
public:
    FixedSafeString() {}
    explicit FixedSafeString(const SafeStringBase<char>& str) : FixedSafeStringBase<char, N>(str) {}
    virtual ~FixedSafeString() {}
};

// called, not inlined, in the original (TextStreamFormat)
template <>
FixedSafeString<32>::FixedSafeString();
// called by the game
template <>
FixedSafeString<17>::FixedSafeString();
template <>
FixedSafeString<64>::FixedSafeString();
} // namespace sead
