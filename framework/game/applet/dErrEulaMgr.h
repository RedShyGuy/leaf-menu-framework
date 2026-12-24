#pragma once

#include "types.h"

namespace applet {
class ErrEulaMgr
{
public:
    ErrEulaMgr() = delete; // (the class is larger, only what is used is here)
    // whether the input of the game is ignored (the menus and the network steps wait; meaning of the two flags unknown)
    static bool IsInputBlocked();
};
} // namespace applet
