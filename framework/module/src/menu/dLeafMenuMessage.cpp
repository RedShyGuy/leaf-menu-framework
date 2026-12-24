#include "menu/dLeafMenuMessage.h"

#include "menu/dLeafMenuLabel.h"
#include "menu/dLeafMenuPane.h"
#include "nw/lyt/lyt_Pane.h"
#include "Sound/dSoundLabel.h"
#include "Sound/dSoundMgr.h"

namespace leaf {
namespace menu {
namespace {
const f32 TEXT_WIDTH = 256.0f;
const s32 TEXT_LINES = 4;
const f32 TEXT_Y = 11.0f;
// a question: the line below it says that it cannot be undone
const s32 QUESTION_LINES = 3;
const f32 QUESTION_Y = 24.0f;
const f32 YES_WIDTH = 96.0f; // (the bubble is narrow at the bottom)
// how dark the board gets behind it
const s32 BLACK_ALPHA = 150;

// the look of the kinds: the color of the edge, and a sign at the top (not everybody can tell the colors apart)
struct Look
{
    const char* edge;
    const char* sign; // (NULL: none)
    SeID sound;
};
const Look LOOKS[Message::KIND_NUM] = {
    {"P_msg_info", NULL, SE_SYS_DIALOGUE_OPEN},
    {"P_msg_warning", "N_sign_warning", SE_SYS_DIALOGUE_OPEN},
    {"P_msg_error", "N_sign_error", SE_SYS_DIALOGUE_ERROR_OPEN},
};
} // namespace

LeafMenuMessage::LeafMenuMessage() : m_pLayout(NULL), m_Frame(0), m_IsOpen(false) {}

void LeafMenuMessage::Setup(::Layout* layout)
{
    m_pLayout = layout;
    m_Text.Setup(layout->FindTextBox("T_msg"), layout->FindTextBox("R_msg"), TEXT_WIDTH, TEXT_LINES);
    m_Ok.Setup(layout->FindTextBox("T_msgok"));
    m_Ok.Set(MESSAGE_FILE, LABEL_OK);
    m_Undo.Setup(layout->FindTextBox("T_msg_undo"));
    m_Undo.Set(MESSAGE_FILE, LABEL_NO_UNDO);
    m_No.Setup(layout->FindTextBox("T_msgno"));
    m_No.Set(MESSAGE_FILE, LABEL_CANCEL);
    m_Yes.Setup(layout->FindTextBox("T_msgyes"));
    SetFrame(0);
}

void LeafMenuMessage::Open(const char* file, const Message& message)
{
    m_Text.SetLineMax(TEXT_LINES);
    m_Text.Set(file, message.label);
    Show(message.kind, false);
}

void LeafMenuMessage::OpenQuestion(const char* file, const Entry& entry)
{
    m_Text.SetLineMax(QUESTION_LINES);
    m_Text.Set(file, entry.confirmLabel);
    m_Yes.Set(file, entry.label, 0.0f, YES_WIDTH);
    Show(Message::KIND_WARNING, true);
}

void LeafMenuMessage::Show(Message::Kind kind, bool isQuestion)
{
    for (s32 i = 0; i < Message::KIND_NUM; i++) {
        pane::SetVisible(*m_pLayout, LOOKS[i].edge, i == kind);
        if (LOOKS[i].sign != NULL) {
            pane::SetVisible(*m_pLayout, LOOKS[i].sign, i == kind);
        }
    }
    pane::SetVisible(*m_pLayout, "T_msg_undo", isQuestion);
    m_pLayout->FindPane("T_msg")->SetTranslate(nn::math::VEC3(0.0f, isQuestion ? QUESTION_Y : TEXT_Y, 0.0f));
    m_IsOpen = true;
    SoundMgr::PlaySound(LOOKS[kind].sound, 0.0f);
}

void LeafMenuMessage::Close()
{
    m_IsOpen = false;
}

void LeafMenuMessage::Update()
{
    if (IsMoving()) {
        SetFrame(m_IsOpen ? m_Frame + 1 : m_Frame - 1);
    }
}

s32 LeafMenuMessage::GetEndFrame() const
{
    return m_IsOpen ? pane::POP_FRAMES : 0;
}

void LeafMenuMessage::SetFrame(s32 frame)
{
    m_Frame = frame;
    pane::SetVisible(*m_pLayout, "N_msg", frame > 0);
    pane::SetPopFrame(m_pLayout->FindPane("N_msg_win"), frame);
    m_pLayout->FindPane("P_msg_black")->m_Alpha = static_cast<u8>(BLACK_ALPHA * frame / pane::POP_FRAMES);
    m_pLayout->m_IsAnimationChanged = 1;
}
} // namespace menu
} // namespace leaf
