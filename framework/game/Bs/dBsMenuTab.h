#pragma once

#include "types.h"
#include "Other/dBase.h"
#include "Other/dLayout.h"
#include "oml/framework/dProcess.h"
#include "script/dRenderGarden.h"
#include "ssys/ma/lyt/dAnimation.h"
#include "ssys/ma/lyt/dArcResAccReader.h"
#include "state/dMode.h"

namespace nw::lyt {
class Group;
class Pane;
} // namespace nw::lyt

// The tab bar of the menus on the lower screen (Layout/Menu/menu_tab.arc): eleven tabs that open the menus (item,
// design, reference, TPC, friend list, plus, chat, emotions, post, call, back), with in/out animations per tab, the
// blinking marks of a best friend online and of the party list, and the image post dialog.
class BsMenuTab : public ::Base, public ::state::Mode<BsMenuTab>
{
public:
    enum TabName
    {
        TAB_ITEM = 0,
        TAB_DESIGN = 1,
        TAB_REFERENCE = 2,
        TAB_TPC = 3,
        TAB_FRIEND_LIST = 4,
        TAB_PLUS = 5,
        TAB_CHAT = 6,
        TAB_MANP = 7,
        TAB_POST = 8,
        TAB_CALL = 9,
        TAB_BACK = 10,
        TAB_NUM = 11,
    };

    // the bits of s_Flags
    enum Flag
    {
        FLAG_MAP_1 = 1 << 0,
        FLAG_MAP_2 = 1 << 1,
        FLAG_MAP_4 = 1 << 2,         // (also: a menu may be created on stage 164)
        MENU_IN = 1 << 3,
        MENU_IN_DONE = 1 << 4,
        MENU_OUT = 1 << 5,           // the menu (or the common dialog) goes out
        FLAG_40 = 1 << 6,            // (the keyboard)
        FLAG_80 = 1 << 7,            // (the keyboard)
        FLAG_100 = 1 << 8,           // (the keyboard)
        FLAG_KEEP_MAP = 1 << 9,      // the map and room manager are not updated
        FLAG_NO_DEMO_CHECK = 1 << 10, // IsDemoRunning is false
        DO_NOT_UPDATE_BUTTONS = 1 << 11,
        FLAG_ERASE_HOUSE = 1 << 12,   // (BsMenuModelHomeBoard) the player and the model home are erased
        FLAG_BLOCK_PLAYER = 1 << 13,  // (BsMenuModelHomeBoard) the person is never shown again
        INVENTORY_TAB_ONLY = 1 << 14,
        FLAG_RESET_MASK = 0x3C00,
    };

    // the requests of the menus to the tab bar (BsMenuMgr::s_Unknown950D24, read once per frame by ApplyRequest;
    // after the state they start)
    enum Request
    {
        REQUEST_TAB_OUT = 0,
        REQUEST_TAB_IN = 1,
        REQUEST_MAP_SYNC = 2,
        REQUEST_MENU_OUT = 3,
        REQUEST_MY_DESIGN_EXIT = 4,
        REQUEST_MY_DESIGN_ENTER = 5,
        REQUEST_ALL_TOP_TABS_IN = 6,
        REQUEST_ALL_TOP_TABS_OUT = 7,
        REQUEST_TOP_TAB_IN = 8,
        REQUEST_TOP_TAB_OUT = 9,
        REQUEST_BOTTOM_TAB_IN = 10,
        REQUEST_NONE = 11,
    };

    BsMenuTab();
    ~BsMenuTab();
    oml::framework::Result Initialize();
    oml::framework::Result Finalize();
    oml::framework::Result Calc();
    oml::framework::Result Draw();

    ssys::ma::lyt::ArcResAccReader m_ArcReader;  // 0x0038
    ::Layout m_MenuTab;                           // 0x0280 menu_tab.bclyt
    ssys::ma::lyt::Animation m_In;               // 0x03CC menu_tab_in
    ssys::ma::lyt::Animation m_Out;              // 0x03F4 menu_tab_out
    ssys::ma::lyt::Animation m_ChatOnly;         // 0x041C menu_tab_chat_only (frame 1: the emotions are there)
    ssys::ma::lyt::Animation m_FriendOn;         // 0x0444 menu_tab_friend_on
    ssys::ma::lyt::Animation m_PlusOn;           // 0x046C menu_tab_plus_on
    alignas(4) u8 m_ButtonControl1[0x184];      // 0x0494 the tabs except chat and emotions, ButtonActionControlEx
    alignas(4) u8 m_ButtonControl2[0x184];      // 0x0618 chat and emotions, ButtonActionControlEx
    alignas(4) u8 m_ActionNodes[0x10AC];   // 0x079C, ButtonActionNodeEx[TAB_NUM]
    script::RenderGarden m_Render;               // 0x1848 the text of the call tab
    s32 m_SelectionDelay;                        // 0x190C
    bool m_Active;                               // 0x1910 the tab bar is shown (set by BsMenuMgr every frame)
    bool m_InSoundPlayed;                        // 0x1911
    u8 m_IsIn;                                   // 0x1912
    bool m_Animating;                            // 0x1913
    u8 m_IsOut;                                  // 0x1914
    bool m_NewFriendOnline;                      // 0x1915
    s8 m_TabSelection;                           // 0x1916 (read by BsMenuMgr::Func6D3334)
    u8 m_TopTabMode;                             // 0x1917
    bool m_AnimatingLower;                       // 0x1918
    bool m_AnimatingOutLower;                    // 0x1919
    u8 m_Unknown0x191A;                          // 0x191A the image post dialog ended without posting
    s8 m_CurrentTab;                             // 0x191B TabName (TAB_NONE)
    u8 m_Mode;                                   // 0x191C TabMode
    u8 _padding191D[3];                          // 0x191D
    nw::lyt::Group* m_pGroups[TAB_NUM];          // 0x1920 G_*_00
    nw::lyt::Pane* m_pPanes[TAB_NUM];            // 0x194C N_*_00
    nw::lyt::Pane* m_pChatScrn;                  // 0x1978 N_chat_scrn_00
    nw::lyt::Pane* m_pManp;                      // 0x197C N_manp_00
    nw::lyt::Pane* m_pFriOn;                     // 0x1980 N_fri_on
    nw::lyt::Pane* m_pMark;                      // 0x1984 P_mark
    nw::lyt::Pane* m_pImTab01;                   // 0x1988 im_tab_01
    nw::lyt::Pane* m_pImTab0;                    // 0x198C im_tab_00
    nw::lyt::Group* m_pGFriOn;                   // 0x1990 G_fri_on
    nw::lyt::Group* m_pGPlusOn;                  // 0x1994 G_plus_on
    f32 m_ChatX;                                 // 0x1998 the x of N_chat_scrn_00 in the layout
    f32 m_ManpX;                                 // 0x199C the x of N_manp_00 in the layout
    s32 m_Unknown0x19A0;                         // 0x19A0 the number of best friends online
    s32 m_FriendOnTime;                          // 0x19A4 the blinks left of the friend mark
    s32 m_PlusOnTime;                            // 0x19A8 the blinks left of the plus tab
    s32 m_DialogMode;                            // 0x19AC the step of the image post dialog
    // the tabs that do not take B (bit 0: the menu goes out, bit 1: the back tab is hidden)
    u16 m_DisableBits;                           // 0x19B0
    u16 m_VisibleTabsBits;                       // 0x19B2 the tabs that are shown
    u16 m_BoundTabAnimsBits;                     // 0x19B4 the tabs whose in/out animation runs (TAB_BITS_BOUND)
    u8 _padding19B6[2];                          // 0x19B6

    static u32 s_Flags;
};
ASSERT_SIZE(BsMenuTab, 0x19B8);
