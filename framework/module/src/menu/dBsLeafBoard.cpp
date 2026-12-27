#include "menu/dBsLeafBoard.h"

#include "Bs/dBsMenuBg.h"
#include "Bs/dBsMenuTab.h"
#include "game/dGameScreen.h"
#include "menu/dLeafMenuLabel.h"
#include "menu/dLeafMenuPane.h"
#include "nw/lyt/lyt_Pane.h"
#include "Sound/dSoundLabel.h"
#include "Sound/dSoundMgr.h"

namespace leaf {
namespace menu {
namespace {
// the archives of the game with the textures of the layouts
const char* const TEXTURE_ARCHIVES[game::LayoutFile::TEXTURE_ARCHIVE_MAX] = {
    "Layout/ItemWin/item_scrn_sel.arc",
    "Layout/Menu/menu_tab.arc",
    "Layout/common/cmn_btn.arc",
    "Layout/plate/plate.arc", // (the hills)
    "Layout/event/event.arc", // (the pencil and the leaf)
    "Layout/common/cmn_dialog_A.arc", // (the bubble of a message)
};
// the memory of the drawing commands (the number pad of the game has 0x5400 for about 40 pictures and texts, a window has about
// 250)
const u32 CMD_CACHE_SIZE = 0x30000;
// the map takes a few frames to close
const s32 WAIT_FRAMES_MAX = 120;

// The plate: its place grows with the title.
const f32 PLATE_WIDTH = 196.0f;
const f32 PLATE_BORDER = 62.0f;
const f32 PLATE_TEXT_WIDTH = 144.0f; // (a wide plate looks like a bar, not like a sign)
// the back button: with an arrow its text is a little to the right
const f32 BACK_TEXT_X = 8.0f;
const f32 BACK_TEXT_WIDTH = 84.0f;
const f32 CLOSE_TEXT_WIDTH = 104.0f;
} // namespace

BsLeafBoard::BsLeafBoard(LeafMenuButton* buttons, s32 buttonNum)
    : m_Cursor(&m_Control, buttons),
      m_Dialog(&m_Control, &m_Cursor, buttons, buttonNum - LeafMenuDialog::BUTTON_NUM), m_Frame(0), m_pAllButtons(buttons),
      m_AllButtonNum(buttonNum), m_IsBgChanged(false)
{
}

game::LayoutFile::State BsLeafBoard::ReadBoard(const char* archive)
{
    return m_File.Read(archive, TEXTURE_ARCHIVES);
}

bool BsLeafBoard::BuildBoard(const char* name)
{
    m_Layout.m_pArcReader = m_File.GetReader();
    return m_Layout.Build(name, NULL, CMD_CACHE_SIZE);
}

void BsLeafBoard::SetupBoard()
{
    m_Title.Setup(m_Layout.FindTextBox("T_title"));
    m_Back.Setup(m_Layout.FindTextBox("T_back"));
    m_Dialog.SetupTexts(&m_Layout);
    Move("N_all", 0.0f);
}

void BsLeafBoard::BeginButtons()
{
    const ButtonActionControl::Description desc = {
        m_File.GetReader(), &m_Layout, NULL, NULL, NULL, NULL, NULL, LeafMenuCursor::TIMER, NULL,
    };
    m_Control.Initialize(desc, NULL);
}

void BsLeafBoard::EndButtons()
{
    m_Dialog.SetupButtons(&m_Layout);
    for (s32 i = 0; i < m_AllButtonNum; i++) {
        m_Control.AddNode(&m_pAllButtons[i], false);
    }
    m_Control.SetFlags(ButtonActionControl::ENABLE_BUTTON_SHORTCUT | ButtonActionControl::DISABLED);
    ButtonActionControl::DisableHandCursor();
}

bool BsLeafBoard::IsScreenFree()
{
    return game::IsGameScreenHidden() || ++m_Frame >= WAIT_FRAMES_MAX;
}

void BsLeafBoard::ShowBackground()
{
    BsMenuBg::s_pInstance->ChangeBg(BsMenuTab::TAB_ITEM);
    m_IsBgChanged = true;
    SoundMgr::PlaySound(SE_SYS_MAIN_TAB_UI_OPEN, 0.0f);
    m_Frame = 0;
}

void BsLeafBoard::RestoreBackground()
{
    if (m_IsBgChanged && BsMenuBg::s_pInstance != NULL) {
        BsMenuBg::s_pInstance->ChangeBg(BsMenuTab::TAB_BACK);
    }
    m_IsBgChanged = false;
}

bool BsLeafBoard::MoveIn()
{
    Move("N_all", static_cast<f32>(++m_Frame) / MOVE_FRAMES);
    return m_Frame >= MOVE_FRAMES;
}

bool BsLeafBoard::MoveOut()
{
    Move("N_all", static_cast<f32>(--m_Frame) / MOVE_FRAMES);
    return m_Frame <= 0;
}

f32 BsLeafBoard::Move(const char* pane, f32 rate)
{
    // (fast at first, slow at the end)
    const f32 rest = 1.0f - rate;
    const f32 y = -BOARD_DISTANCE * rest * rest;
    m_Layout.FindPane(pane)->SetTranslate(nn::math::VEC3(0.0f, y, 0.0f));
    m_Layout.m_IsAnimationChanged = 1;
    return y;
}

void BsLeafBoard::SetPlate(const char* file, const char* label)
{
    m_Title.Set(file, label, 0.0f, PLATE_TEXT_WIDTH);
    f32 width = m_Title.GetWidth() + PLATE_BORDER;
    if (width < PLATE_WIDTH) {
        width = PLATE_WIDTH;
    }
    m_Layout.FindPane("P_tag")->m_Size.width = width;
    m_Layout.FindPane("P_tag_sh")->m_Size.width = width;
    m_Layout.m_IsAnimationChanged = 1;
}

void BsLeafBoard::SetBackLabel(const char* label, bool hasArrow)
{
    SetVisible("P_back_arr", hasArrow);
    nw::lyt::Pane* text = m_Layout.FindPane("T_back");
    text->SetTranslate(nn::math::VEC3(hasArrow ? BACK_TEXT_X : 0.0f, 0.0f, 0.0f));
    text->m_Size.width = hasArrow ? BACK_TEXT_WIDTH : CLOSE_TEXT_WIDTH;
    m_Back.Set(MESSAGE_FILE, label);
}

void BsLeafBoard::SetVisible(const char* pane, bool isVisible)
{
    pane::SetVisible(m_Layout, pane, isVisible);
}
} // namespace menu
} // namespace leaf
