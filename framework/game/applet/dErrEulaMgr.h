#pragma once

#include "types.h"

namespace applet {
// The messages of the system over the game, e.g. the errors of the network (only what is used is here). While one is open the
// game stands still.
class ErrEulaMgr
{
public:
    static const u32 TEXT_LENGTH = 1900;

    // what the applet of the system shows
    struct Parameter
    {
        enum Type
        {
            TYPE_CODE = 0,
            TYPE_TEXT = 1,
        };

        s32 type;                 // 0x000 Type
        s32 errorCode;            // 0x004
        u16 screen;               // 0x008
        u16 language;             // 0x00A
        char16 text[TEXT_LENGTH]; // 0x00C TYPE_TEXT
    };

    ErrEulaMgr() = delete;

    // whether the input of the game is ignored (the menus and the network steps wait; meaning of the two flags unknown)
    static bool IsInputBlocked();
    // Shows the error code at the end of the frame; m_Parameter can still be changed until then. false: another one is open
    static bool Request(s32 errorCode, bool isStopped);

    static ErrEulaMgr* s_pInstance;

    u8 unk_0x0[0x28];
    Parameter m_Parameter; // 0x28
};
static_assert(offsetof(ErrEulaMgr, m_Parameter) == 0x28);
static_assert(sizeof(ErrEulaMgr::Parameter) == 0xEE4);
} // namespace applet
