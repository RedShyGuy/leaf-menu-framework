#pragma once

#include "types.h"
#include "nn/math/math_Vector2.h"

// The touch screen as the menus of the game see it: updated once per frame by the system task (SystemTask::calc), reset
// when the system task starts and by BsMenuMgr::Calc while BsMenuMgr::m_IsCancel is set. All.
struct TouchState
{
    TouchState() = delete; // (the class is larger, only what is used is here)
    u8 isTouch;            // 0x00
    u8 isChanged;          // 0x01 touched or released in this frame
    s16 x;                 // 0x02 the current position (-1: none)
    s16 y;                 // 0x04
    s16 startX;            // 0x06 where the touch began
    s16 startY;            // 0x08
    s16 lastX;             // 0x0A the last touched position
    s16 lastY;             // 0x0C
    u8 holdFrames;         // 0x0E the frames since the touch began (at most FRAMES_MAX)
    u8 releaseFrames;      // 0x0F the frames since the release (at most FRAMES_MAX)
    // the values of the previous frame
    s16 prevStartX;        // 0x10
    s16 prevStartY;        // 0x12
    s16 prevLastX;         // 0x14
    s16 prevLastY;         // 0x16
    u8 prevHoldFrames;     // 0x18
    u8 prevReleaseFrames;  // 0x19
    u8 prevIsTouch;        // 0x1A
    u8 prevIsChanged;      // 0x1B
    s16 prevY;             // 0x1C
    // the last touched position in the coordinates of the lower screen layouts (origin in the middle, y upwards)
    nn::math::VEC2 position; // 0x20
};

extern TouchState g_TouchState;
