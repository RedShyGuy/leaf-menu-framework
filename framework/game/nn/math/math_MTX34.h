#pragma once

#include "types.h"

namespace nn::math {
class MTX34
{
public:
    f32 m[3][4];    // row-major, column 3 is the translation
};
ASSERT_SIZE(MTX34, 0x30);
} // namespace nn::math
