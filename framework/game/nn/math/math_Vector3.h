#pragma once

#include "types.h"

namespace nn::math {
// the plain data of a VEC3 (resources hold it)
struct VEC3_
{
    f32 x;
    f32 y;
    f32 z;
};

struct VEC3 : public VEC3_
{
    VEC3() {}
    VEC3(f32 fx, f32 fy, f32 fz)
    {
        x = fx;
        y = fy;
        z = fz;
    }
    VEC3(const VEC3_& v)
    {
        x = v.x;
        y = v.y;
        z = v.z;
    }
};
ASSERT_SIZE(VEC3_, 0xC);
ASSERT_SIZE(VEC3, 0xC);
} // namespace nn::math
