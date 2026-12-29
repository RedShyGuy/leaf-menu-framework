#pragma once

#include "types.h"
#include "Other/dBase.h"
#include "applet/dErrEulaMgr.h"
#include "oml/framework/dProcess.h"
#include "sead/seadControllerBase.h"
#include "sead/seadControllerWrapper.h"
#include "state/dMode.h"

class BsHandCursor;
class BsMenuBg;
class BsMenuChat;
class BsMenuMain;
class BsMenuMap;
class BsMenuRandomHeadsUp;
class BsMenuReaction;
class BsMenuRoomMgr;
class BsMenuTab;
struct SvMail;

// Opens one menu process at a time (CreateMenuProcess: requested, then created by the state "通常" as a child
// of the last open menu), keeps the lasting menu processes (main, background, tabs, hand cursor, map and room
// manager), the input of the menus and the data the menus are opened with.
class BsMenuMgr : public ::Base, public ::state::Mode<BsMenuMgr>
{
public:
    enum Menu : u8 // (only what is used)
    {
        MENU_SETUP_TIME_CLOCK = 46, // the date and the time of the game
        MENU_NO_PROCESS = 139,
    };
    enum Input
    {
        INPUT_A_0 = 1 << 0,        // (A as well)
        INPUT_B_1 = 1 << 1,        // (B as well)
        INPUT_A = 1 << 2,
        INPUT_B = 1 << 3,
        INPUT_X = 1 << 4,
        INPUT_Y = 1 << 5,
        INPUT_START = 1 << 6,
        INPUT_SELECT = 1 << 7,
        INPUT_L = 1 << 8,
        INPUT_R = 1 << 9,
        INPUT_DPAD_UP = 1 << 10,
        INPUT_DPAD_DOWN = 1 << 11,
        INPUT_DPAD_LEFT = 1 << 12,
        INPUT_DPAD_RIGHT = 1 << 13,
        INPUT_CPAD_UP = 1 << 14,
        INPUT_CPAD_DOWN_15 = 1 << 15,  // (circle pad down as well)
        INPUT_CPAD_DOWN = 1 << 16,
        INPUT_CPAD_LEFT = 1 << 17,
        INPUT_CPAD_RIGHT = 1 << 18,
    };

    BsMenuMgr();
    ~BsMenuMgr();
    oml::framework::Result Initialize();
    oml::framework::Result Finalize();
    oml::framework::Result Calc();
    oml::framework::Result Draw();

    // the player may open a menu (the menus test it before they open; the meaning of the flags is unknown)
    static bool CanOpenMenuThink();
    bool IsPressed(unsigned long input);

    // the inline input tests of the menus; no input while the error applet blocks it
    bool IsTrigOrRepeat(u32 input) const
    {
        return !applet::ErrEulaMgr::IsInputBlocked() && ((m_Controller.mPadTrig | m_Controller.mPadRepeat) & input) != 0;
    }

    // whether no menu is open or requested
    static bool IsIdle();
    // requests a menu that has no argument (false: another one is open or no menu is allowed now)
    static bool OpenMenuForResult(Menu menu);
    static void Func6D32A0();
    static u8 s_Unknown950D24;
    static u8 s_Unknown950D25;     // the state of the map: 0 shown, 1 created, 2 nothing to do
    static u8 s_RoomMgrState;      // like s_Unknown950D25, for the room manager
    static BsMenuMgr* s_pInstance;

    bool m_IsBgShown;                   // 0x38 the background of the menus is shown (set every frame)
    bool m_IsMapShown;                  // 0x39 the map / room of the lower screen is shown (set every frame)
    bool m_Unknown0x3A;                 // 0x3A
    bool m_Unknown0x3B;                 // 0x3B
    bool m_Unknown0x3C;                 // 0x3C
    bool m_Unknown0x3D;                 // 0x3D
    bool m_Unknown0x3E;                 // 0x3E
    bool m_IsRandomHeadsUpCreated;      // 0x3F
    u8 m_HandMode;                      // 0x40 1: the hand cursor is used
    u8 m_Unknown0x41;                   // 0x41
    u8 m_Unknown0x42;                   // 0x42 (0..3)
    sead::ControllerWrapper m_Controller; // 0x44
    s32 m_Unk1;                         // 0x1D4
    BsMenuMain* m_pBsMenuMain;          // 0x1D8
    BsMenuBg* m_pBsMenuBg;              // 0x1DC
    BsMenuTab* m_pBsMenuTab;            // 0x1E0
    BsMenuMap* m_pBsMenuMap;            // 0x1E4 (the menu process; the code creates BsMenuMap there)
    BsMenuRoomMgr* m_pRoomMgr;          // 0x1E8
    BsMenuChat* m_pBsMenuChat;          // 0x1EC the open chat menu
    BsMenuReaction* m_pBsMenuReaction;  // 0x1F0 the open reaction menu
    BsHandCursor* m_pBsHandCursor;      // 0x1F4
    BsMenuRandomHeadsUp* m_pBsMenuRandomHeadsUp; // 0x1F8
    // the cursor id of the ButtonActionControl that owns the cursor (14 at the start; 12/13 = cancelled)
    u8 m_HandGrabTimer;                 // 0x1FC
    u8 m_CurrentActionNodeIndex;        // 0x1FD the node index of that control
    bool m_IsLocked;                    // 0x1FE no new menu (Lock; cleared by Reset)
    SvMail* m_pMail;                    // 0x200 the letter of the letter menus
    u32 m_BoardMessage;                 // 0x204 (SvBulletinBoardMessage*) the message the bulletin board shows first
    bool m_IsCancel;                    // 0x208
};
// parameters of the software keyboard (the editor sets the first two)
extern u32 g_Unknown98D508[3];
ASSERT_SIZE(BsMenuMgr, 0x20C);
