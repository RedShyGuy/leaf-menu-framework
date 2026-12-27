#include "menu/dLeafMenuCursor.h"

#include "Bs/dBsMenuMgr.h"
#include "Other/dTouchState.h"

namespace leaf {
namespace menu {
void LeafMenuCursor::SetEnabled(bool isEnabled)
{
    m_pControl->SetFlags(ButtonActionControl::DISABLED, !isEnabled);
    if (!isEnabled) {
        ButtonActionControl::DisableHandCursor();
    }
}

void LeafMenuCursor::SetStart(s32 button)
{
    // (this index counts only the buttons that are shown)
    s32 index = 0;
    for (s32 i = 0; i < button; i++) {
        if (m_pButtons[i].IsActivated()) {
            index++;
        }
    }
    m_pControl->m_CurrentIndex = index;
    BsMenuMgr::s_pInstance->m_CurrentActionNodeIndex = index;
}

void LeafMenuCursor::SetFirst(s32 button)
{
    SetStart(button);
    if (BsMenuMgr::s_pInstance->m_HandMode != 0) {
        // (without a button the cursor keys do nothing)
        m_pControl->SelectByIndex(button);
    }
}

void LeafMenuCursor::Focus(s32 button)
{
    BsMenuMgr::s_pInstance->m_HandMode = 1;
    BsMenuMgr::s_pInstance->m_HandGrabTimer = TIMER;
    SetFirst(button);
}

bool LeafMenuCursor::IsShown() const
{
    const BsMenuMgr* mgr = BsMenuMgr::s_pInstance;
    return mgr->m_HandMode != 0 && mgr->m_HandGrabTimer == TIMER && m_pControl->HasCurrent();
}

void LeafMenuCursor::Restart()
{
    BsMenuMgr* mgr = BsMenuMgr::s_pInstance;
    if (!g_TouchState.isTouch && !m_pControl->HasCurrent() && mgr->m_HandMode != 0 && mgr->m_HandGrabTimer == TIMER) {
        mgr->m_HandMode = 0;
    }
}

void LeafMenuCursor::BeginSideways()
{
    m_pControl->m_CursorInput = BsMenuMgr::INPUT_A;
}

void LeafMenuCursor::MoveSideways(s32 left, s32 right)
{
    if (g_TouchState.isTouch || m_pControl->IsSelectOkOngoing()) {
        return;
    }
    Restart();
    BsMenuMgr* mgr = BsMenuMgr::s_pInstance;
    const bool isLeft = mgr->IsPressed(BsMenuMgr::INPUT_DPAD_LEFT | BsMenuMgr::INPUT_CPAD_LEFT);
    if (!isLeft && !mgr->IsPressed(BsMenuMgr::INPUT_DPAD_RIGHT | BsMenuMgr::INPUT_CPAD_RIGHT)) {
        return;
    }
    LeafMenuButton& button = m_pButtons[isLeft ? left : right];
    if (!button.IsActivated() || (mgr->m_HandMode != 0 && m_pControl->GetCurrent() == &button)) {
        return;
    }
    Focus(button.GetIndex());
    button.PlaySound();
}

s32 LeafMenuCursor::TakePressed()
{
    if (!m_pControl->IsSelectOkDone()) {
        return BUTTON_NONE;
    }
    const s32 button = m_pControl->GetPressedIndex();
    m_pControl->UnselectActive();
    m_pControl->Reset();
    return button;
}
} // namespace menu
} // namespace leaf
