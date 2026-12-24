#pragma once

#include "types.h"

namespace nn::fnd {
struct DateTimeParameters;
} // namespace nn::fnd

namespace time {
extern nn::fnd::DateTimeParameters s_CurrentDate;

// the date of the game (NOIPA: GCC would see that it returns a constant address and merge the calls; the
// original calls it every time)
inline const nn::fnd::DateTimeParameters* GetCurrentDate()
{
    return &s_CurrentDate;
}
} // namespace time
