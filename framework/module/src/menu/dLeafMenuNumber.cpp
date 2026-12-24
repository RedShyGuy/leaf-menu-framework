#include "menu/dLeafMenuNumber.h"

#include "menu/dLeafMenuEntry.h"
#include "menu/dLeafMenuLabel.h"
#include "menu/dLeafMenuPane.h"
#include "nw/lyt/lyt_Pane.h"

namespace leaf {
namespace menu {
namespace {
// the pad is this much higher than in the menus of the game, so its frame fits on the board
const f32 PAD_Y = 8.0f;
} // namespace

void LeafMenuNumber::Setup(::Layout* layout)
{
    m_pLayout = layout;
    m_Value.Setup(layout->FindTextBox("T_input"));
    m_Max.Setup(layout->FindTextBox("T_max"));
    m_MaxOver.Setup(layout->FindTextBox("T_max_over"));
    m_Pad.Setup();
    m_IsReady = true;
}

void LeafMenuNumber::Finalize()
{
    if (m_IsReady) {
        m_Pad.Finalize();
    }
}

void LeafMenuNumber::Open(const Entry& entry)
{
    m_Max.SetNumber(MESSAGE_FILE, LABEL_MAX, entry.max);
    m_MaxOver.SetNumber(MESSAGE_FILE, LABEL_MAX, entry.max);
    SetMaxColor(false);
    const s32 value = entry::GetValue(entry);
    m_ShownValue = value;
    m_Value.SetNumber(value);
    m_Pad.m_IsDisabled = false;
    m_Pad.m_IsFirstInput = false;
    m_Pad.m_Max = entry.max;
    m_Pad.m_Value = value;
    m_Pad.StartIn();
    // (with its first frame, before it is drawn)
    m_Pad.m_Layout.Animate();
}

void LeafMenuNumber::Close()
{
    m_Pad.m_Control.UnselectActive();
    m_Pad.StartOut();
}

void LeafMenuNumber::EndClose()
{
    while (m_Pad.IsBusy()) {
        m_Pad.Call();
    }
}

void LeafMenuNumber::Update()
{
    // (the pad takes a digit within its Update, when the button has bounced)
    const bool wasPressing = m_Pad.m_Control.IsSelectOkOngoing();
    const bool isTooMuch = wasPressing && IsDigitTooMuch();
    m_Pad.Update();
    if (wasPressing && !m_Pad.m_Control.IsSelectOkOngoing()) {
        SetMaxColor(isTooMuch);
    }
    if (m_Pad.m_Value != m_ShownValue) {
        m_ShownValue = m_Pad.m_Value;
        m_Value.SetNumber(GetValue());
        m_pLayout->m_IsAnimationChanged = 1;
    }
}

void LeafMenuNumber::MoveWith(f32 y)
{
    // (its own animation has another speed: the difference goes to the pane above it)
    ::Layout& layout = m_Pad.m_Layout;
    const f32 ownY = layout.FindPane("N_all")->m_Translate.y;
    layout.GetRootPane()->SetTranslate(nn::math::VEC3(0.0f, PAD_Y + y - ownY, 0.0f));
    layout.Animate();
}

bool LeafMenuNumber::IsDigitTooMuch()
{
    // (GetPressedIndex only knows it after the bounce)
    const ButtonActionNode* button = m_Pad.m_Control.GetCurrent();
    const s32 digit = button != NULL ? button->GetIndex() : -1;
    if (digit < 0 || digit >= TenkeyPad::BUTTON_CLEAR) {
        return false;
    }
    // (as TenkeyPad::OnPress, which then takes the maximum)
    const u64 value = m_Pad.m_IsFirstInput ? digit : m_Pad.m_Value * 10 + digit;
    return value > m_Pad.m_Max;
}

void LeafMenuNumber::SetMaxColor(bool isOver)
{
    pane::SetVisible(*m_pLayout, "T_max", !isOver);
    pane::SetVisible(*m_pLayout, "T_max_over", isOver);
    m_pLayout->m_IsAnimationChanged = 1;
}
} // namespace menu
} // namespace leaf
