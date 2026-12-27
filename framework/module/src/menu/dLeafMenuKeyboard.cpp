#include "menu/dLeafMenuKeyboard.h"

#include "Bs/dBsMenuMgr.h"
#include "Bs/dBsSkb.h"
#include "dDiagnose.h"
#include "lyt/dAnmObject.h"
#include "lyt/dTextAreaOneLineComTitle.h"
#include "menu/dLeafMenuEntry.h"
#include "menu/dLeafMenuText.h"
#include "nw/lyt/lyt_TextBox.h"
#include "Other/dProcMgr.h"
#include "Other/dRegion.h"
#include "script/dSys2DUiLabel.h"
#include "script/dWordFix.h"
#include "script/dWordPtr.h"
#include "sead/seadHeap.h"
#include "ssys/ma/dAllocator.h"
#include "ssys/ma/lyt/lyt_Api.h"
#include "sys/dSwkbd.h"

namespace leaf {
namespace menu {
namespace keyboard {
namespace {
// The archives of the keyboard (0x6B400 bytes) and a rest for its layouts. The game does not check its memory: with too
// little it crashes.
const u32 MEMORY_MIN = 0x90000;
// KeyboardParam::acceptMode: not empty and not only spaces
const s32 ACCEPT_MODE_NOT_EMPTY = 2;
// KeyboardParam::_unknown0x004: one button less than it has
const s32 BUTTONS_TWO = 1;
// The game makes the field of its keyboard as long as the kind of the text needs it: 8 letters of a name, 20 of the name of
// a design; in Japan and Korea 6 and 12. (Only the field and the title depend on these two kinds, and the title gets
// replaced.)
struct FieldLength
{
    u32 name;
    u32 designName;
};
const FieldLength FIELD_LENGTH = {8, 20};
const FieldLength FIELD_LENGTH_ASIA = {6, 12};
const u32 TITLE_LENGTH = 48; // (the letters m_Title of the title window can hold)

enum State
{
    STATE_OPENING, // the keyboard is being loaded
    STATE_INPUT,
    STATE_CLOSING,
};
State s_State;
BsSkb* s_pKeyboard;
const char* s_pFile;
char16 s_Text[TEXT_SIZE_MAX];

const FieldLength& GetFieldLength()
{
    const u32 region = GetRegionIndex();
    return region == REGION_INDEX_JAPAN || region == REGION_INDEX_KOREA ? FIELD_LENGTH_ASIA : FIELD_LENGTH;
}

void SetParam(const Entry& entry)
{
    const FieldLength& field = GetFieldLength();
    const u32 lengthMax = entry.textSize - 1;
    // (as BsMenuEdit::Enter_NameInput, the name of a design)
    sys::KeyboardParam& param = sys::g_KeyboardParam;
    param._unknown0x004 = BUTTONS_TWO;
    param._unknown0x115[5] = 1;
    param._unknown0x115[6] = 1;
    param._unknown0x115[7] = 1;
    param.acceptMode = ACCEPT_MODE_NOT_EMPTY;
    param.flags = sys::KeyboardParam::FLAG_CHECK_TEXT;
    param.maxLength = lengthMax < field.designName ? lengthMax : field.designName;
    param.isNewlineAllowed = false;
    param.isFullWidthMask = false;
    BsMenuMgr::Func6D32A0();
    g_Unknown98D508[0] = SYS_2D_UI_BUTTON_BACK;
    g_Unknown98D508[1] = SYS_2D_UI_BUTTON_CONFIRM;
    sys::g_KeyboardKind =
        lengthMax > field.name ? sys::KEYBOARD_KIND_DESIGN_NAME : sys::KEYBOARD_KIND_PLAYER_NAME;
    sys::g_pInitialText = reinterpret_cast<wchar_t*>(s_Text);
    sys::g_pTextBuffer = reinterpret_cast<wchar_t*>(s_Text);
    sys::g_IsBufferOwned = false;
}

// the title and the picture of the entry instead of those of the kind
void SetTitle(const Entry& entry)
{
    lyt::TextAreaOneLineComTitle* window = static_cast<lyt::TextAreaOneLineComTitle*>(s_pKeyboard->m_pTextArea);
    script::RenderRubySet& title = window->m_Title;
    script::WordFix<TITLE_LENGTH> word;
    ReadText(&word, s_pFile, entry.titleLabel != NULL ? entry.titleLabel : entry.label);
    FitLine(title.m_pText, title.m_pText->m_FontSize, TITLE_LENGTH - 1, &word);
    title.m_pText2->SetFontSize(title.m_pText->m_FontSize); // (its shadow)
    title.SetText(&word);
    title.CommitText();
    s_pKeyboard->m_pTitleIconAnim->ApplyFrame(static_cast<f32>(entry.icon));
    window->m_State = lyt::Object::STATE_CHANGED;
}
} // namespace

bool Open(const char* file, const Entry& entry)
{
    if (ssys::ma::lyt::GetAllocator()->m_pHeap->getFreeSize() < MEMORY_MIN) {
        Diagnose(DIAGNOSE_MEMORY);
        return false;
    }
    script::WordPtr text(s_Text, entry.textSize);
    text.Clear();
    entry::GetText(entry, &text);
    SetParam(entry);
    s_pKeyboard = static_cast<BsSkb*>(ProcMgr::Create(PROC_BS_SKB, 0, PROC_TYPE_BASE));
    if (s_pKeyboard == NULL) {
        Diagnose(DIAGNOSE_MENU);
        return false;
    }
    s_pKeyboard->m_IsResultUsed = false;
    s_pFile = file;
    s_State = STATE_OPENING;
    return true;
}

bool Update(const Entry& entry)
{
    // (the game sets the instance when everything is loaded, and clears it when the keyboard is gone. It can also end it
    // itself, with all menus.)
    const bool isThere = BsSkb::s_pInstance != NULL;
    switch (s_State) {
    case STATE_OPENING:
        if (isThere) {
            SetTitle(entry);
            s_State = STATE_INPUT;
        }
        return false;
    case STATE_INPUT:
        if (isThere && sys::g_IsFinished) {
            s_pKeyboard->OnClose();
            s_State = STATE_CLOSING;
        }
        break;
    case STATE_CLOSING:
        break;
    }
    if (isThere) {
        return false;
    }
    s_pKeyboard = NULL;
    sys::g_pInitialText = NULL;
    if (sys::g_IsFinished && sys::g_KeyboardParam.result == sys::KEYBOARD_RESULT_OK) {
        entry::SetText(entry, script::WordPtr(s_Text, entry.textSize));
    }
    return true;
}
} // namespace keyboard
} // namespace menu
} // namespace leaf
