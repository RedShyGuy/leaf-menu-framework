#include "menu/dLeafMenuButton.h"

#include "nw/lyt/lyt_Pane.h"
#include "Other/dPaneVisible.h"
#include "Other/dTouchState.h"
#include "ssys/ma/lyt/dLayout.h"

namespace leaf {
namespace menu {
namespace {
const f32 LEVEL_STEP = 0.25f;
// the size at level 1 and what the bounce takes away at its start
const f32 SELECT_GROWTH = 0.03f;
const f32 OK_SHRINK = 0.10f;
const s32 OK_FRAMES = 6;
const f32 ALPHA_MAX = 255.0f;
} // namespace

void LeafMenuButton::Setup(ssys::ma::lyt::Layout* layout, const char* hitPane, const char* root, const char* highlight,
                           s32 index, u32 input, SeID okSound)
{
    Info info;
    info.pane = layout->FindPane(hitPane);
    info.group = NULL;
    info.pos = nn::math::VEC2(0.0f, 0.0f);
    info.input = input;
    info.index = index;
    info.cursorCallback = NULL;
    Initialize(info);
    m_pLayout = layout;
    m_pRoot = layout->FindPane(root);
    m_pHighlight = highlight != NULL ? layout->FindPane(highlight) : NULL;
    SetSeOk(okSound);
    SetOkSoundEnabled(true);
}

void LeafMenuButton::SetShown(bool isShown)
{
    SetFlagVisible(m_pRoot, isShown);
    SetEnabled(isShown);
}

bool LeafMenuButton::IsShown() const
{
    return (m_pRoot->m_Flag & nw::lyt::Pane::FLAG_VISIBLE) != 0;
}

void LeafMenuButton::SetEnabled(bool isEnabled)
{
    if (isEnabled) {
        Activate();
    } else {
        Deactivate();
        Rest();
    }
}

void LeafMenuButton::Rest()
{
    m_Level = 0.0f;
    m_OkFrame = 0;
    UpdatePanes();
}

void LeafMenuButton::FUN_002b72e0()
{
    const bool isBouncing = m_IsImmediate && m_OkFrame > 0;
    if (isBouncing) {
        m_OkFrame--;
    }
    const f32 target = m_IsPressed ? 1.0f : 0.0f;
    if (m_Level < target) {
        m_Level += LEVEL_STEP;
    } else if (m_Level > target) {
        m_Level -= LEVEL_STEP;
    } else if (m_OkFrame == 0 && !isBouncing) {
        return;
    }
    UpdatePanes();
}

void LeafMenuButton::BeginSelectOk()
{
    // (a touch chooses in the frame after its end)
    m_IsOk = !g_TouchState.prevIsTouch || g_TouchState.position.x >= m_OkLeft;
    if (m_IsOk) {
        m_OkFrame = OK_FRAMES;
        PlayOkSound();
    }
}

void LeafMenuButton::EndSelectOk()
{
    if (!m_IsImmediate) {
        m_OkFrame = 0;
        UpdatePanes();
    }
}

bool LeafMenuButton::IsOkOngoing() const
{
    return !m_IsImmediate && m_OkFrame > 0;
}

void LeafMenuButton::DoOk()
{
    m_OkFrame--;
}

void LeafMenuButton::Animate(ssys::ma::lyt::Animation&, bool)
{
    // (FUN_002b72e0 moves the panes)
}

void LeafMenuButton::UpdatePanes()
{
    const f32 growth = m_IsGrowing ? SELECT_GROWTH * m_Level : 0.0f;
    const f32 scale = 1.0f + growth - OK_SHRINK * m_OkFrame / OK_FRAMES;
    m_pRoot->SetScale(nn::math::VEC2(scale, scale));
    if (m_pHighlight != NULL) {
        m_pHighlight->m_Alpha = static_cast<u8>(m_Level * ALPHA_MAX);
    }
    m_pLayout->m_IsAnimationChanged = 1;
}
} // namespace menu
} // namespace leaf
