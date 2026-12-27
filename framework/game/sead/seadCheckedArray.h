#pragma once

#include "types.h"

namespace sead {
// (the name is not known)
template <typename T, s32 N>
class CheckedArray
{
public:
    T mBuffer[N];
};
} // namespace sead
