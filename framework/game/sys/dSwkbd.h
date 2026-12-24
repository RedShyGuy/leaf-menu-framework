#pragma once

#include "types.h"

namespace sys {
// the parameters of the software keyboard (set by the menus that open it)
struct KeyboardParam
{
    KeyboardParam() = delete; // (the class is larger, only what is used is here)
    s32 _unknown0x000;            // 0x000 (reset by Create)
    s32 _unknown0x004;            // 0x004 (< 3)
    s32 acceptMode;               // 0x008 (< 5) when the text is accepted, see IsTextAcceptable
    s32 isMasked;                 // 0x00C (< 3) the characters are shown as '*' (a password)
    s32 _unknown0x010;            // 0x010
    s32 _unknown0x014;            // 0x014
    u32 flags;                    // 0x018 FLAG_*
    s32 _unknown0x01C;            // 0x01C
    u16 maxLength;                // 0x020
    u16 _unknown0x022;            // 0x022
    u16 maxDigits;                // 0x024 with FLAG_DIGITS: the digits allowed (0: none)
    u16 rows[3][17];              // 0x026 characters of three rows (each ends with 0 within 16 characters)
    s32 _unknown0x08C;            // 0x08C
    u16 _unknown0x090[65];        // 0x090
    u8 _unknown0x112;             // 0x112
    bool isNewlineAllowed;        // 0x113 a line feed may be typed while nothing is being composed
    bool isFullWidthMask;         // 0x114 masked characters are shown as the full-width '＊' (and at most 32)
    u8 _unknown0x115[11];         // 0x115
    s32 initialTextOffset;        // 0x120 -1: no initial text (else an offset into g_pInitialText)
    s32 _unknown0x124;            // 0x124
    s32 _unknown0x128;            // 0x128
    s32 _unknown0x12C;            // 0x12C
    s32 _unknown0x130;            // 0x130
    u16 _unknown0x134;            // 0x134
    s32 result;                   // 0x138 KeyboardResult
    // the NG word check of the text (BsSkb; Create: at most 64 characters, no line feed)
    static const u32 FLAG_CHECK_TEXT = 1 << 4;
};

// the values of KeyboardParam::result
enum KeyboardResult
{
    KEYBOARD_RESULT_INVALID = -2,   // the parameters were invalid
    KEYBOARD_RESULT_NONE = -1,
    KEYBOARD_RESULT_DONE = 0,       // the button of a keyboard with one button
    KEYBOARD_RESULT_CANCEL = 1,     // the left button of a keyboard with two buttons
    KEYBOARD_RESULT_OK = 2,         // the right button of a keyboard with two buttons
    KEYBOARD_RESULT_UNKNOWN_3 = 3,  // a keyboard with three buttons: another button than 1 and 5 (it finishes)
    KEYBOARD_RESULT_UNKNOWN_4 = 4,  // a keyboard with three buttons: the button 5
    KEYBOARD_RESULT_UNKNOWN_5 = 5,  // a keyboard with three buttons: the button 1
};
extern bool g_IsFinished;                         // the keyboard has ended (or could not be made)
extern bool g_IsBufferOwned;                      // g_pTextBuffer is deleted by Destroy

// the kinds of the keyboard (g_KeyboardKind; names after the menus that set them and the titles of
// TextAreaOneLineComTitle; 17 and 18: more characters are forbidden)
enum KeyboardKind
{
    KEYBOARD_KIND_CHAT = 0,
    KEYBOARD_KIND_COMMENT = 1,           // the comment of the TPC
    KEYBOARD_KIND_BIRTHDAY = 2,
    KEYBOARD_KIND_FRIEND_CHAT = 3,       // the chat of the best friends
    KEYBOARD_KIND_YOUR_NAME = 4,
    KEYBOARD_KIND_TOWN_NAME = 5,
    KEYBOARD_KIND_NICKNAME = 6,
    KEYBOARD_KIND_CATCHPHRASE = 7,
    KEYBOARD_KIND_GREETING = 8,
    KEYBOARD_KIND_EXHIBIT_NAME = 9,
    KEYBOARD_KIND_SONG_REQUEST = 10,
    KEYBOARD_KIND_PLAYER_NAME = 11,
    KEYBOARD_KIND_TOWN_NAME_2 = 12,
    KEYBOARD_KIND_DESIGN_NAME = 13,
    KEYBOARD_KIND_SEARCH = 14,           // the search of the catalog
    KEYBOARD_KIND_BOARD = 15,            // the bulletin board
    KEYBOARD_KIND_LETTER = 16,
    KEYBOARD_KIND_DREAM_ADDRESS = 17,
    KEYBOARD_KIND_DREAM_ADDRESS_2 = 18,
    KEYBOARD_KIND_NONE = 19,             // after the keyboard of the chat
};
extern u8 g_KeyboardKind;                         // KeyboardKind
extern wchar_t* g_pInitialText;
extern wchar_t* g_pTextBuffer;
extern KeyboardParam g_KeyboardParam;
} // namespace sys
