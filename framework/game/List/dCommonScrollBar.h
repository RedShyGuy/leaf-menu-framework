#pragma once

#include "types.h"
#include "Button/dButtonActionControl.h"
#include "Button/dButtonActionNode.h"
#include "Other/dLayout.h"
#include "ssys/ma/lyt/dAnimation.h"
#include "ssys/ma/lyt/dArcResAccReader.h"
#include "ssys/st/dList.h"

namespace nn::math {
struct VEC2;
} // namespace nn::math

namespace nw::lyt {
class Group;
class Pane;
} // namespace nw::lyt

enum ScrollBarSize
{
    SCROLL_BAR_SIZE_LARGE,
    SCROLL_BAR_SIZE_MEDIUM,
    SCROLL_BAR_SIZE_SMALL,
};

struct ScrollBarDescription
{
    typedef void (*Callback)(void* container);

    ScrollBarSize size;      // 0x00
    f32 scrollSpace;         // 0x04 the distance of one scroll step
    s32 scrollSteps1;        // 0x08 the visible items
    s32 scrollSteps2;        // 0x0C the items
    s32 unk0;                // 0x10
    Callback onScroll;       // 0x14 called with the container when the scroll changes
    Callback onSelect;       // 0x18 called when the selected item changes by the pad
};

class CommonScrollBar
{
public:
    // the values of m_Mode: what moves the scroll bar
    enum Mode
    {
        MODE_NONE,
        MODE_PAD,          // the cursor keys
        MODE_TOUCH,        // the touch screen
        MODE_HAND_CURSOR,  // the hand cursor of the menus
    };

    CommonScrollBar(void* container);
    virtual ~CommonScrollBar();
    // a touch on the bar (not the thumb): the thumb jumps there and is dragged
    virtual void OnTouchTrack(const nn::math::VEC2& pos);
    // the touch on the thumb, the arrows and the bar
    virtual void UpdateTouch();
    // the dragged thumb follows the position
    virtual void OnDragMove(const nn::math::VEC2& pos);
    // the thumb moves by dy this frame (falls into ClampThumbMove)
    virtual void MoveThumb(f32 dy);
    // the panes of the list follow the scroll
    virtual void UpdateContents();

    void Initialize(const ScrollBarDescription& desc);
    void SetParent(nw::lyt::Pane* parent);
    void Process();
    s32 GetScroll() const { return m_Scroll; }

    // the scroll position (clamped); the thumb, the contents and the arrows follow
    void Scroll(s32 pos);
    // the number of items (isKeepScroll: the scroll stays where it can)
    void SetItemNum(u32 num, bool isKeepScroll);
    ssys::ma::lyt::ArcResAccReader m_ArcReader;   // 0x004
    Layout m_Layout;                              // 0x24C scrl_bar.bclyt
    ssys::ma::lyt::Animation m_SelectAnim;        // 0x398 scrl_bar_select.bclan (the thumb is selected)
    ssys::ma::lyt::Animation m_TouchAnim;         // 0x3C0 scrl_bar_touch.bclan (an arrow is pressed)
    ssys::ma::lyt::Animation m_KindAnim;          // 0x3E8 scrl_bar_kind.bclan (the size)
    ssys::ma::lyt::Animation m_NgAnim;            // 0x410 scrl_bar_ng.bclan (an arrow cannot scroll)
    ssys::st::List m_Contents;                    // 0x438 ContentNodes
    ScrollBarSize m_Size;                         // 0x444
    ButtonActionNode m_Arrows[2];                 // 0x448 up, down
    ButtonActionControl m_Control;                // 0x608
    alignas(4) u8 m_Repeat[0xC];                       // 0x6EC, RepeatCounter
    bool m_IsFrozen;                              // 0x6F8
    bool m_IsThumbSelected;                       // 0x6F9
    bool m_IsDragging;                            // 0x6FA
    bool m_IsTrackTouched;                        // 0x6FB (this frame)
    bool m_IsPadEnabled;                          // 0x6FC
    bool m_IsScrollByPad;                         // 0x6FD the cursor keys scroll instead of moving the selection
    bool m_IsBoard;                               // 0x6FE board_scrl_bar layout (CommonScrollBarWidth); the arrow buttons do nothing
    bool m_IsSelectSoundPlayed;                   // 0x6FF
    bool m_IsPadModeEntered;                      // 0x700 (this frame)
    bool m_Unknown0x701;                          // 0x701 (Finalize disables the hand cursor)
    bool m_IsHorizontal;                         // 0x702 the arrows play the left/right sounds
    bool m_IsAudioSelectSound;                   // 0x703 a new selection plays SE_SYS_AUDIO_TITLE_SELECTED
    f32 m_BarTop;                                 // 0x704 the y of N_barT_pos_00
    f32 m_BarBottom;                              // 0x708 the y of N_barB_pos_00
    f32 m_ScrollPerUnit;                          // 0x70C scroll space per unit of the bar
    f32 m_ThumbMove;                              // 0x710 the move of the thumb in this frame
    f32 m_ThumbTop;                               // 0x714 the y of the thumb at scroll 0
    f32 m_GrabOffset;                             // 0x718 from the thumb to the touch
    s32 m_Scroll;                                 // 0x71C
    s32 m_MaxScroll;                              // 0x720
    f32 m_ScrollRemainder;                        // 0x724 the part of a step the dragged thumb is beyond the scroll
    s32 m_Selected;                               // 0x728 (-1: none)
    f32 m_HalfSpace;                              // 0x72C
    f32 m_ThumbPan;                               // 0x730 the sound pans
    f32 m_UpArrowPan;                             // 0x734
    f32 m_DownArrowPan;                           // 0x738
    f32 m_SoundTop;                               // 0x73C the drag sound plays when the thumb passes these
    f32 m_SoundBottom;                            // 0x740
    Mode m_Mode;                                  // 0x744
    f32 m_ScrollSpace;                            // 0x748
    s32 m_VisibleNum;                             // 0x74C
    s32 m_ItemNum;                                // 0x750
    u32 m_Unknown0x754;                           // 0x754 (at least the item number)
    ScrollBarDescription::Callback m_OnScroll;    // 0x758
    void (*m_OnSelect)(void* container, s32 selected, s32 prev); // 0x75C
    void* m_pContainer;                           // 0x760
    nw::lyt::Pane* m_pThumb;                      // 0x764 N_btn_00
    nw::lyt::Pane* m_pThumbCenter;                // 0x768 P_btnC_00
    nw::lyt::Pane* m_pThumbTopShadow;             // 0x76C P_btnT_sh_00
    nw::lyt::Pane* m_pThumbCenterShadow;          // 0x770 P_btnC_sh_00
    nw::lyt::Pane* m_pThumbBottomShadow;          // 0x774 P_btnB_sh_00
    nw::lyt::Pane* m_pThumbTopBounding;           // 0x778 B_btnT_00
    nw::lyt::Pane* m_pThumbCenterBounding;        // 0x77C B_btnC_00
    nw::lyt::Pane* m_pThumbBottomBounding;        // 0x780 B_btnB_00
    nw::lyt::Pane* m_pBar;                        // 0x784 B_bar_00
    nw::lyt::Pane* m_pAll;                        // 0x788 N_All
    nw::lyt::Group* m_pThumbGroup;                // 0x78C G_btn_00
    nw::lyt::Group* m_pUpArrowGroup;              // 0x790 G_triT_00
    nw::lyt::Group* m_pDownArrowGroup;            // 0x794 G_triB_00
};
ASSERT_SIZE(ScrollBarDescription, 0x1C);
ASSERT_SIZE(CommonScrollBar, 0x798);
