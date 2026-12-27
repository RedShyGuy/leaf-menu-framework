#include "menu/dBsLeafUpdate.h"

#include "Bs/dBsMenuMgr.h"
#include "dDiagnose.h"
#include "dRomFile.h"
#include "game/dTitleScreen.h"
#include "leaf/dPlugin.h"
#include "menu/dLeafMenuLabel.h"
#include "menu/dLeafMenuPane.h"
#include "nw/lyt/lyt_Pane.h"
#include "nw/lyt/lyt_TextBox.h"
#include "script/dWordCPtr.h"
#include "script/dWordFix.h"
#include "sead/seadHeap.h"
#include "sead/seadHeapMgr.h"
#include "ssys/ma/dAllocator.h"
#include "ssys/ma/lyt/dLayoutMgr.h"
#include "ssys/ma/lyt/lyt_Api.h"
#include "update/dUpdate.h"

namespace leaf {
namespace menu {
namespace {
const char* const LAYOUT_ARCHIVE = LEAF_ROM_FILE("Layout/leaf/leaf_update.arc");
const char* const LAYOUT_NAME = "leaf_update.bclyt";
// (as BsLeafBoard)
const char* const TEXTURE_ARCHIVES[game::LayoutFile::TEXTURE_ARCHIVE_MAX] = {
    "Layout/common/cmn_btn.arc",
    "Layout/common/cmn_dialog_A.arc",
    "Layout/ItemWin/item_scrn_sel.arc",
    "Layout/Menu/menu_tab.arc",
};
// the memory of the drawing commands
const u32 CMD_CACHE_SIZE = 0x10000;

// the bar of the progress, from its round ends on
const f32 BAR_WIDTH = 198.0f;
const f32 BAR_WIDTH_MIN = 14.0f;
const s32 PERCENT_MAX = 100;

// in a text: a value comes here
const char16 VALUE_MARK = '@';

typedef script::WordFix<LeafMenuParagraph::READ_LENGTH> LongWord;
const u32 NAME_LENGTH = 60;
typedef script::WordFix<NAME_LENGTH> Name;

// "Leaf Menu 1.2.3"
void ReadName(Name* name)
{
    script::WordFix<NAME_LENGTH - update::VERSION_SIZE> project;
    ReadText(&project, GetPlugin().messageFile, GetPlugin().root.label);
    name->Copy(project);
    char16 version[1 + update::VERSION_SIZE] = {' '};
    for (u32 i = 0; i < update::VERSION_SIZE; i++) {
        version[1 + i] = update::GetVersion()[i];
    }
    name->Append(script::WordCPtr(version, 1 + update::VERSION_SIZE));
}

// (none of these texts has a tag)
void ReadTextWithValue(LongWord* word, const char* label, const char16* value)
{
    LongWord source;
    ReadText(&source, MESSAGE_FILE, label);
    char16* out = word->GetWord();
    const char16* const end = out + LeafMenuParagraph::READ_LENGTH - 1;
    for (const char16* c = source.GetWord(); *c != 0 && out < end; c++) {
        if (*c != VALUE_MARK) {
            *out++ = *c;
            continue;
        }
        for (const char16* from = value; *from != 0 && out < end; from++) {
            *out++ = *from;
        }
    }
    *out = 0;
}
} // namespace

struct BsLeafUpdate::PageLook
{
    Message::Kind kind;
    const char* label;
    f32 textY;
    s32 lineMax;
    const char* okLabel; // (NULL: a question)
    const char* noLabel;
    const char* yesLabel;
    const char* noteLabel; // (NULL: none)
    u32 okInput;
};

const BsLeafUpdate::PageLook BsLeafUpdate::PAGES[PAGE_NUM] = {
    {Message::KIND_INFO, LABEL_UPDATE_FOUND, 26.0f, 3, NULL, LABEL_LATER, LABEL_INSTALL, LABEL_UPDATE_NOTE, 0},
    // (not the A button: who presses it a second time does not want to cancel)
    {Message::KIND_INFO, LABEL_UPDATE_LOADING, 34.0f, 3, LABEL_CANCEL, NULL, NULL, NULL, BsMenuMgr::INPUT_B},
    {Message::KIND_INFO, LABEL_UPDATE_DONE, 14.0f, 4, LABEL_OK, NULL, NULL, NULL, BsMenuMgr::INPUT_A | BsMenuMgr::INPUT_B},
    {Message::KIND_ERROR, LABEL_UPDATE_FAILED, 4.0f, 4, LABEL_OK, NULL, NULL, NULL, BsMenuMgr::INPUT_A | BsMenuMgr::INPUT_B},
};

BsLeafUpdate* BsLeafUpdate::s_pInstance = NULL;

BsLeafUpdate::BsLeafUpdate()
    : m_Cursor(&m_Control, m_Buttons), m_Dialog(&m_Control, &m_Cursor, m_Buttons, 0), m_Page(PAGE_NONE), m_ShownPercent(-1),
      m_IsClosing(false), m_IsCancelled(false), m_IsRestarting(false)
{
    s_pInstance = this;
}

BsLeafUpdate::~BsLeafUpdate()
{
    s_pInstance = NULL;
}

oml::framework::Result BsLeafUpdate::Initialize()
{
    game::PauseTitleScreen(true);
    sead::ScopedCurrentHeapSetter setter(ssys::ma::lyt::GetAllocator()->m_pHeap);
    const game::LayoutFile::State state = m_File.Read(LAYOUT_ARCHIVE, TEXTURE_ARCHIVES);
    if (state == game::LayoutFile::STATE_LOADING) {
        return oml::framework::RESULT_RETRY;
    }
    if (state == game::LayoutFile::STATE_READY && m_Layout.m_pArcReader == NULL) {
        m_Layout.m_pArcReader = m_File.GetReader();
        if (!m_Layout.Build(LAYOUT_NAME, NULL, CMD_CACHE_SIZE)) {
            m_Layout.m_pArcReader = NULL;
        }
    }
    if (m_Layout.m_pArcReader == NULL) {
        // (the window ends at once)
        Diagnose(DIAGNOSE_LAYOUT);
        update::Decline();
        return oml::framework::RESULT_SUCCESS;
    }
    if (!m_File.FreeTextureArchives()) {
        return oml::framework::RESULT_RETRY;
    }
    m_Dialog.SetupTexts(&m_Layout);
    m_Note.Setup(m_Layout.FindTextBox("T_note"));
    m_Note.Set(MESSAGE_FILE, LABEL_UPDATE_NOTE);
    m_Percent.Setup(m_Layout.FindTextBox("T_percent"));
    SetupButtons();
    return oml::framework::RESULT_SUCCESS;
}

oml::framework::Result BsLeafUpdate::Finalize()
{
    // (the game can end the window too)
    game::PauseTitleScreen(false);
    return oml::framework::RESULT_SUCCESS;
}

oml::framework::Result BsLeafUpdate::Calc()
{
    if (m_Page != PAGE_NONE) {
        UpdatePage();
    } else {
        const Page page = GetPage();
        if (page == PAGE_NONE) {
            StopSelf();
            return oml::framework::RESULT_SUCCESS;
        }
        // After Cancel the thread needs a moment. If it was too late, the end comes anyway.
        if (!m_IsRestarting && (!m_IsCancelled || page == PAGE_DONE)) {
            OpenPage(page);
        }
    }
    if (m_Layout.m_IsAnimationChanged) {
        m_Layout.Animate();
    }
    return oml::framework::RESULT_SUCCESS;
}

oml::framework::Result BsLeafUpdate::Draw()
{
    if (m_Page != PAGE_NONE) {
        ssys::ma::lyt::LayoutMgr::Get()->Register(&m_Layout, true);
    }
    return oml::framework::RESULT_SUCCESS;
}

BsLeafUpdate::Page BsLeafUpdate::GetPage()
{
    switch (update::GetState()) {
    case update::STATE_FOUND:
        return PAGE_QUESTION;
    case update::STATE_LOADING:
    case update::STATE_INSTALLING:
        return PAGE_PROGRESS;
    case update::STATE_INSTALLED:
        return PAGE_DONE;
    case update::STATE_FAILED:
        return PAGE_FAILED;
    default:
        return PAGE_NONE;
    }
}

void BsLeafUpdate::SetupButtons()
{
    const ButtonActionControl::Description desc = {
        m_File.GetReader(), &m_Layout, NULL, NULL, NULL, NULL, NULL, LeafMenuCursor::TIMER, NULL,
    };
    m_Control.Initialize(desc, NULL);
    m_Dialog.SetupButtons(&m_Layout);
    for (LeafMenuButton& button : m_Buttons) {
        m_Control.AddNode(&button, false);
    }
    // (as BsLeafMenu; without FLAG_100 a button is only chosen while the hand is on it)
    m_Control.m_Flags2 = ButtonActionControl::ENABLE_TOUCH | ButtonActionControl::ENABLE_NODE_SHORTCUT |
                         ButtonActionControl::ENABLE_CURSOR_PERMANENT;
    m_Control.SetFlags(ButtonActionControl::ENABLE_BUTTON_SHORTCUT | ButtonActionControl::FLAG_100 |
                       ButtonActionControl::DISABLED);
    ButtonActionControl::DisableHandCursor();
}

void BsLeafUpdate::OpenPage(Page page)
{
    const PageLook& look = PAGES[page];
    Name name;
    ReadName(&name);
    LongWord text;
    ReadTextWithValue(&text, look.label, name.GetWord());
    const LeafMenuMessage::Page message = {
        look.kind, &text, look.textY, look.lineMax, look.okLabel, look.noLabel, look.yesLabel,
    };
    // The cursor is only there for the question, and on "later": who presses A to start the game changes nothing. The single
    // button of the other pages has its keys.
    m_Control.m_CursorInput = 0;
    BsMenuMgr::s_pInstance->m_HandMode = page == PAGE_QUESTION;
    m_Dialog.Open(message, look.okInput);
    m_Page = page;
    m_IsClosing = false;
    pane::SetVisible(m_Layout, "T_note", look.noteLabel != NULL);
    pane::SetVisible(m_Layout, "N_progress", page == PAGE_PROGRESS);
    if (page == PAGE_PROGRESS) {
        ShowProgress();
    }
}

void BsLeafUpdate::UpdatePage()
{
    if (m_Page == PAGE_PROGRESS && !m_IsClosing) {
        ShowProgress();
        if (update::GetState() == update::STATE_INSTALLING) {
            // (now it is too late)
            m_Buttons[LeafMenuDialog::BUTTON_OK].SetShown(false);
        } else if (GetPage() != PAGE_PROGRESS) {
            m_Dialog.Close();
            m_IsClosing = true;
        }
    }
    const bool isAway = m_Dialog.Update();
    // (it pops together with the bubble)
    m_Layout.FindPane("N_extra")->SetScale(m_Layout.FindPane("N_msg_win")->m_Scale);
    const LeafMenuDialog::Button button = m_Dialog.TakePressed();
    if (button != LeafMenuDialog::BUTTON_NUM) {
        m_IsClosing = true;
        Decide(button);
    }
    if (isAway) {
        m_Page = PAGE_NONE;
    }
}

void BsLeafUpdate::Decide(LeafMenuDialog::Button button)
{
    switch (m_Page) {
    case PAGE_QUESTION:
        if (button == LeafMenuDialog::BUTTON_YES) {
            update::Accept();
        } else {
            update::Decline();
        }
        break;
    case PAGE_PROGRESS:
        update::Cancel();
        m_IsCancelled = true;
        break;
    case PAGE_DONE:
        // (the title screen stays paused until the game has ended)
        game::RestartGame();
        m_IsRestarting = true;
        break;
    default:
        update::Decline();
        break;
    }
}

void BsLeafUpdate::ShowProgress()
{
    const s32 percent = update::GetPercent();
    if (percent == m_ShownPercent) {
        return;
    }
    m_ShownPercent = percent;
    const f32 width = BAR_WIDTH_MIN + (BAR_WIDTH - BAR_WIDTH_MIN) * percent / PERCENT_MAX;
    pane::SetPillWidth(m_Layout, "N_barfill", width);
    m_Layout.FindPane("N_fill")->SetTranslate(nn::math::VEC3((width - BAR_WIDTH) / 2.0f, 0.0f, 0.0f));
    script::WordFix<NAME_LENGTH> number;
    FormatNumber(&number, percent);
    LongWord text;
    ReadTextWithValue(&text, LABEL_PERCENT, number.GetWord());
    m_Percent.SetWord(text);
    m_Layout.m_IsAnimationChanged = 1;
}
} // namespace menu
} // namespace leaf
