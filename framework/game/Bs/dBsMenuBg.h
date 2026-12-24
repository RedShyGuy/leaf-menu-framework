#pragma once

#include "types.h"
#include "Other/dBase.h"
#include "Other/dLayout.h"
#include "oml/framework/dProcess.h"
#include "ssys/ma/lyt/dAnimation.h"
#include "ssys/ma/lyt/dArcResAccReader.h"
#include "state/dMode.h"

namespace nw::lyt {
class Pane;
} // namespace nw::lyt

// The frame of the "kind" animation selects the pattern of the background: one for the current stage
// (UpdateStageFrame) or one for the menu (ChangeBg); the upper screen has its own pattern (StartChange).
class BsMenuBg : public ::Base, public ::state::Mode<BsMenuBg>
{
public:
    BsMenuBg();
    ~BsMenuBg();
    oml::framework::Result Initialize();
    oml::framework::Result Finalize();
    oml::framework::Result Calc();
    oml::framework::Result Draw();

    // the background of the lower screen changes to the pattern of a menu (-1: the pattern of the stage)
    void ChangeBg(long kind);
    static BsMenuBg* s_pInstance;

    ssys::ma::lyt::ArcResAccReader m_Reader;   // 0x038 Layout/Menu/mvmnt_undscrn.arc
    ::Layout m_Layout;                          // 0x280 mvmnt_undscrn.bclyt (lower screen)
    ::Layout m_TopLayout;                       // 0x3CC mvmnt_undscrn.bclyt (upper screen)
    ssys::ma::lyt::Animation m_LoopAnim;        // 0x518 mvmnt_undscrn_loop (lower screen)
    ssys::ma::lyt::Animation m_KindAnim;        // 0x540 mvmnt_undscrn_kind (lower screen)
    ssys::ma::lyt::Animation m_ChangeAnim;      // 0x568 mvmnt_undscrn_change (lower screen)
    ssys::ma::lyt::Animation m_TopLoopAnim;     // 0x590 mvmnt_undscrn_loop (upper screen)
    ssys::ma::lyt::Animation m_TopKindAnim;     // 0x5B8 mvmnt_undscrn_kind (upper screen)
    ssys::ma::lyt::Animation m_TopChangeAnim;   // 0x5E0 mvmnt_undscrn_change (upper screen)
    nw::lyt::Pane* m_pBase0;                    // 0x608 P_base_00 (lower screen)
    nw::lyt::Pane* m_pBase1;                    // 0x60C P_base_01 (lower screen; the new pattern while changing)
    bool m_IsShown;                             // 0x610 drawn and calculated while set (set by BsMenuMgr every frame)
    s8 m_TopKind;                               // 0x611 StartChange
    bool m_IsTopShown;                          // 0x612 the upper screen is drawn
    s32 m_MenuKind;                             // 0x614 ChangeBg (-1: the stage)
    u8 m_TopFrames;                             // 0x618 StartChange
    f32 m_KindFrame;                            // 0x61C the frame of the kind animation being changed to
    f32 m_StageFrame;                           // 0x620 the frame of the kind animation of the current stage
};
ASSERT_SIZE(BsMenuBg, 0x624);
