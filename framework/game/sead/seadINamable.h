#pragma once

#include "types.h"
#include "sead/seadSafeStringBase.h"

namespace sead {
// The name of an object (a SafeStringBase that points to the characters of the creator). The
//.
class INamable
{
public:
    explicit INamable(const SafeStringBase<char>& name) : mINamableName(name) {}

    SafeStringBase<char> mINamableName; // 0x0
};
ASSERT_SIZE(INamable, 0x8);
} // namespace sead
