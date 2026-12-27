#include "menu/dLeafMenuDialog.h"

#include "Bs/dBsMenuMgr.h"
#include "Sound/dSoundLabel.h"

namespace leaf {
namespace menu {
LeafMenuDialog::LeafMenuDialog(ButtonActionControl* control, LeafMenuCursor* cursor, LeafMenuButton* buttons, s32 first)
    : m_pControl(control), m_pCursor(cursor), m_pButtons(buttons), m_First(first), m_Next(NULL), m_IsQuestion(false),
      m_HasCursor(false)
{
}

void LeafMenuDialog::SetupButtons(::Layout* layout)
{
    GetButton(BUTTON_OK).Setup(layout, "B_msgok", "N_msgok", "P_msgok_sel", m_First + BUTTON_OK,
                               BsMenuMgr::INPUT_A | BsMenuMgr::INPUT_B, SE_SYS_DECIDE);
    GetButton(BUTTON_NO).Setup(layout, "B_msgno", "N_msgno", "P_msgno_sel", m_First + BUTTON_NO, BsMenuMgr::INPUT_B,
                               SE_SYS_CANCEL);
    GetButton(BUTTON_YES).Setup(layout, "B_msgyes", "N_msgyes", "P_msgyes_sel", m_First + BUTTON_YES, 0, SE_SYS_DECIDE_L);
    for (s32 i = 0; i < BUTTON_NUM; i++) {
        m_pButtons[m_First + i].SetEnabled(false);
    }
}

void LeafMenuDialog::Open(const char* file, const Message& message, bool canUndo)
{
    m_IsQuestion = message.kind == Message::KIND_QUESTION;
    m_Next = message.next;
    m_HasCursor = BsMenuMgr::s_pInstance->m_HandMode != 0;
    m_Message.Open(file, message, canUndo);
    if (m_IsQuestion) {
        m_pCursor->BeginSideways();
    }
    m_pCursor->SetEnabled(false);
    for (s32 i = 0; i < m_First; i++) {
        m_pButtons[i].SetEnabled(false);
    }
    GetButton(BUTTON_OK).SetShown(!m_IsQuestion);
    GetButton(BUTTON_NO).SetShown(m_IsQuestion);
    GetButton(BUTTON_YES).SetShown(m_IsQuestion);
}

bool LeafMenuDialog::Update()
{
    const bool wasMoving = m_Message.IsMoving();
    m_Message.Update();
    if (m_IsQuestion && m_Message.IsOpen() && !wasMoving) {
        m_pCursor->MoveSideways(m_First + BUTTON_NO, m_First + BUTTON_YES);
    }
    m_pControl->Update();
    const s32 button = m_pCursor->TakePressed();
    if (button != LeafMenuCursor::BUTTON_NONE) {
        Decide(button - m_First);
    } else if (wasMoving && !m_Message.IsMoving()) {
        if (!m_Message.IsOpen()) {
            for (s32 i = 0; i < BUTTON_NUM; i++) {
                m_pButtons[m_First + i].SetEnabled(false);
            }
            return true;
        }
        m_pCursor->SetEnabled(true);
        if (m_IsQuestion) {
            // (pressing A twice by mistake changes nothing)
            if (m_HasCursor) {
                m_pCursor->Focus(m_First + BUTTON_NO);
            } else {
                m_pCursor->SetFirst(m_First + BUTTON_NO);
            }
        }
    }
    return false;
}

void LeafMenuDialog::Decide(s32 button)
{
    if (button == BUTTON_NO) {
        m_Next = NULL;
    }
    m_IsQuestion = false;
    m_pCursor->SetEnabled(false);
    m_Message.Close();
}

Message::Next LeafMenuDialog::TakeNext()
{
    const Message::Next next = m_Next;
    m_Next = NULL;
    return next;
}
} // namespace menu
} // namespace leaf
