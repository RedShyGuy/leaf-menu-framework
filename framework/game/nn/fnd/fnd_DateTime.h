#pragma once

#include "types.h"

namespace nn::fnd {
// the day of the week
enum DayOfWeek
{
    DAY_OF_WEEK_SUNDAY = 0,
    DAY_OF_WEEK_MONDAY,
    DAY_OF_WEEK_TUESDAY,
    DAY_OF_WEEK_WEDNESDAY,
    DAY_OF_WEEK_THURSDAY,
    DAY_OF_WEEK_FRIDAY,
    DAY_OF_WEEK_SATURDAY,
};

struct DateTimeParameters
{
    s32 year;          // 0x0
    s8 month;          // 0x4, 1..12
    s8 day;            // 0x5, 1..31
    DayOfWeek dayOfWeek; // 0x6
    s8 hour;           // 0x7
    s8 minute;         // 0x8
    s8 second;         // 0x9
    s16 milliSecond;   // 0xA
};
ASSERT_SIZE(DateTimeParameters, 0xC);
} // namespace nn::fnd
