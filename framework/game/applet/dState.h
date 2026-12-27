#pragma once

#include "types.h"

namespace applet {
// How the game ends. SystemTask::calc looks at it in every frame, stops the sound, the threads and the graphics and then
// does it.
struct State
{
    u8 unk_0x0;
    u8 isExitRequested;    // 0x1 the system wants it
    u8 isRestartRequested; // 0x2 the game starts anew (nn::applet::CTR::detail::RestartApplication)
    u8 isCloseRequested;   // 0x3
};
extern State g_State;
} // namespace applet
