#include "menu/dLeafMenuScroll.h"

#include "nw/lyt/lyt_Material.h"
#include "nw/lyt/lyt_Pane.h"
#include "Other/dTouchState.h"
#include "Sound/dSoundLabel.h"
#include "Sound/dSoundMgr.h"

namespace leaf {
namespace menu {
namespace {
// The length of the bar. The game has three (scrl_bar_kind.bclan), the small one is too short for the board and the next
// one too long; the parts have the same distances as there.
const f32 HALF_LENGTH = 61.0f;
const f32 ARROW_Y = HALF_LENGTH + 13.0f;
const f32 THUMB_Y = HALF_LENGTH - 8.0f;
// (the texture of a half is repeated: its height)
const f32 TEXTURE_HEIGHT = 16.0f;
} // namespace

void LeafMenuScroll::Setup(nw::lyt::Pane* parent, f32 rowSpace)
{
    // (the bar counts a line more than are shown: the lists of the game have one that comes into view. It starts with
    // enough lines to scroll, because it calculates the size of its thumb only then.)
    const ScrollBarDescription desc = {
        SCROLL_BAR_SIZE_SMALL, rowSpace, m_RowNum + 1, m_RowNum + 1, 0, NULL, NULL,
    };
    m_Bar.Initialize(desc);
    SetLength();
    m_Bar.m_IsPadEnabled = false;
    // (else the circle pad would bring the hand cursor)
    m_Bar.m_Control.m_Flags2 = ButtonActionControl::ENABLE_TOUCH;
    m_Bar.SetParent(parent);
    m_IsReady = true;
}

void LeafMenuScroll::SetLength()
{
    ::Layout& layout = m_Bar.m_Layout;
    const char* const halves[] = {"P_barT_00", "P_barB_00"};
    for (const char* half : halves) {
        nw::lyt::Pane* pane = layout.FindPane(half);
        pane->m_Size.height = HALF_LENGTH;
        nw::lyt::TexSRT* srt = pane->GetMaterial(0)->GetTexSRTAry();
        srt->scale.y = HALF_LENGTH / TEXTURE_HEIGHT;
        srt->translate.y = (srt->scale.y - 1.0f) * 0.5f;
    }
    layout.FindPane("B_bar_00")->m_Size.height = 2.0f * HALF_LENGTH;
    layout.FindPane("N_triT_00")->SetTranslate(nn::math::VEC3(0.0f, ARROW_Y, 0.0f));
    layout.FindPane("N_triB_00")->SetTranslate(nn::math::VEC3(0.0f, -ARROW_Y, 0.0f));
    // (SetItemNum calculates the thumb with these)
    m_Bar.m_BarTop = THUMB_Y;
    m_Bar.m_BarBottom = -THUMB_Y;
}

void LeafMenuScroll::Finalize()
{
    // (not CommonScrollBar::Finalize: it needs the hand cursor, which may be gone when the game ends)
    if (m_IsReady) {
        m_Bar.SetParent(NULL);
        m_Bar.m_Layout.UnbindAllAnimation();
        m_IsReady = false;
    }
}

void LeafMenuScroll::SetEntryNum(s32 entryNum, s32 scroll)
{
    m_Bar.SetItemNum(entryNum, false);
    m_Bar.Scroll(scroll);
    m_Bar.m_Layout.Animate();
}

bool LeafMenuScroll::Update()
{
    m_Bar.Process();
    const bool isChanged = m_Bar.m_Layout.m_IsAnimationChanged || g_TouchState.isTouch || g_TouchState.prevIsTouch;
    if (m_Bar.m_Layout.m_IsAnimationChanged) {
        m_Bar.m_Layout.Animate();
    }
    return isChanged;
}

bool LeafMenuScroll::Move(s32 step)
{
    const s32 scroll = m_Bar.GetScroll() + step;
    if (scroll < 0 || scroll > m_Bar.m_MaxScroll) {
        return false;
    }
    m_Bar.Scroll(scroll);
    SoundMgr::PlaySound(SE_SYS_SCROLL_LIST_SELECTED, 0.0f);
    return true;
}
} // namespace menu
} // namespace leaf
