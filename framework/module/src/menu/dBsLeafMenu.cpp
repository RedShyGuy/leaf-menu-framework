#include "menu/dBsLeafMenu.h"

#include "Bs/dBsMenuBg.h"
#include "Bs/dBsMenuMgr.h"
#include "Bs/dBsMenuTab.h"
#include "dDiagnose.h"
#include "dRomFile.h"
#include "game/dGameScreen.h"
#include "menu/dLeafMenuEntry.h"
#include "menu/dLeafMenuInput.h"
#include "menu/dLeafMenuLabel.h"
#include "menu/dLeafMenuPane.h"
#include "nw/lyt/lyt_Pane.h"
#include "Other/dTouchState.h"
#include "settings/dSettings.h"
#include "sead/seadFixedSafeString.h"
#include "sead/seadHeapMgr.h"
#include "Sound/dSoundLabel.h"
#include "Sound/dSoundMgr.h"
#include "ssys/ma/dAllocator.h"
#include "ssys/ma/lyt/dLayoutMgr.h"
#include "ssys/ma/lyt/lyt_Api.h"

namespace leaf {
namespace menu {
namespace {
const char* const LAYOUT_ARCHIVE = LEAF_ROM_FILE("Layout/leaf/leaf_menu.arc");
const char* const LAYOUT_NAME = "leaf_menu.bclyt";
// the archives of the game with the textures of the layout
const char* const TEXTURE_ARCHIVES[game::LayoutFile::TEXTURE_ARCHIVE_MAX] = {
    "Layout/ItemWin/item_scrn_sel.arc",
    "Layout/Menu/menu_tab.arc",
    "Layout/common/cmn_btn.arc",
    "Layout/plate/plate.arc", // (the hills)
    "Layout/event/event.arc", // (the pencil and the leaf)
    "Layout/common/cmn_dialog_A.arc", // (the bubble of a message)
};
// the memory of the drawing commands (the number pad of the game has 0x5400 for about 40 pictures and texts, the board
// has about 250)
const u32 CMD_CACHE_SIZE = 0x30000;
// the owner of the cursor (as the lists and the number pad of the game)
const s32 CURSOR_TIMER = 7;

// the map takes a few frames to close (longer: the menu comes anyway, so the player never gets stuck)
const s32 WAIT_FRAMES_MAX = 120;
// the way of the board from below the screen: slower when it comes than when it goes to make room for the number pad
const s32 MOVE_FRAMES = 12;
const s32 LEAVE_FRAMES = 6;
const f32 BOARD_DISTANCE = 250.0f;

// the distance of the lines in the layout
const f32 ROW_SPACE = 39.0f;
// all lines of a page go up to the scroll bar, or to the edge of the board when there is none
const f32 ROW_WIDTH = 288.0f;
const f32 ROW_WIDTH_SCROLL = 263.0f;
// The titles: their place grows with them.
const f32 PLATE_WIDTH = 196.0f;
const f32 PLATE_BORDER = 62.0f;
const f32 PLATE_TEXT_WIDTH = 144.0f; // (a wide plate looks like a bar, not like a sign)
const f32 TAB_LEFT = -156.0f;
const f32 TAB_WIDTH = 180.0f;
const f32 TAB_BORDER = 28.0f;
const f32 TAB_TEXT_WIDTH = 228.0f; // (the version is beside it)
// the back button: with an arrow its text is a little to the right
const f32 BACK_TEXT_X = 8.0f;
const f32 BACK_TEXT_WIDTH = 84.0f;
const f32 CLOSE_TEXT_WIDTH = 104.0f;

typedef sead::FixedSafeString<17> PaneName;
} // namespace

BsLeafMenu* BsLeafMenu::s_pInstance = NULL;
BsLeafMenu::Place BsLeafMenu::s_Place;
const Entry* BsLeafMenu::s_pRequestedText = NULL;

BsLeafMenu::BsLeafMenu()
    : m_Scroll(ROW_NUM), m_State(STATE_WAIT), m_Frame(0), m_Depth(0), m_ShownScroll(0), m_Selected(INDEX_NONE),
      m_Answer(NULL), m_pQuestion(NULL), m_pNextNumber(NULL), m_pNumberEntry(NULL), m_pTextEntry(NULL), m_OpenRow(0),
      m_HasCursor(false), m_IsBgChanged(false)
{
    s_pInstance = this;
}

BsLeafMenu::~BsLeafMenu()
{
    s_pInstance = NULL;
}

oml::framework::Result BsLeafMenu::Initialize()
{
    // (the heap of the menus, as BsMenuMgr::UpdateRequest)
    sead::ScopedCurrentHeapSetter setter(ssys::ma::lyt::GetAllocator()->m_pHeap);
    const game::LayoutFile::State state = m_File.Read(LAYOUT_ARCHIVE, TEXTURE_ARCHIVES);
    const game::LayoutFile::State infoState = m_Info.Read();
    const bool isNumberRead = m_Number.Read();
    if (state == game::LayoutFile::STATE_LOADING || infoState == game::LayoutFile::STATE_LOADING || !isNumberRead) {
        return oml::framework::RESULT_RETRY;
    }
    m_Layout.m_pArcReader = m_File.GetReader();
    if (state == game::LayoutFile::STATE_ERROR || infoState == game::LayoutFile::STATE_ERROR ||
        !m_Layout.Build(LAYOUT_NAME, NULL, CMD_CACHE_SIZE) || !m_Info.Build()) {
        // (the menu ends at once)
        Diagnose(DIAGNOSE_LAYOUT);
        m_State = STATE_END;
        return oml::framework::RESULT_SUCCESS;
    }
    const bool isFreed = m_File.FreeTextureArchives();
    if (!m_Info.FreeTextureArchives() || !isFreed) {
        return oml::framework::RESULT_RETRY;
    }
    m_Info.Setup();
    m_Number.Setup(&m_Layout);
    m_Message.Setup(&m_Layout);
    m_Scroll.Setup(m_Layout.FindPane("N_scroll"), ROW_SPACE);
    SetupButtons();
    SetupTexts();
    m_Levels[0].page = &GetPlugin().root;
    m_Levels[0].scroll = 0;
    m_Levels[0].row = 0;
    SetMode(MODE_LINES);
    const bool isSelected = RestorePlace();
    SetInfoIcon();
    ShowLevel(isSelected);
    Move("N_all", 0.0f);
    return oml::framework::RESULT_SUCCESS;
}

oml::framework::Result BsLeafMenu::Finalize()
{
    // (the game can end the menu too)
    RestoreBackground();
    m_Scroll.Finalize();
    m_Number.Finalize();
    return oml::framework::RESULT_SUCCESS;
}

oml::framework::Result BsLeafMenu::Calc()
{
    switch (m_State) {
    case STATE_WAIT:
        if (game::IsGameScreenHidden() || ++m_Frame >= WAIT_FRAMES_MAX) {
            BsMenuBg::s_pInstance->ChangeBg(BsMenuTab::TAB_ITEM);
            m_IsBgChanged = true;
            SoundMgr::PlaySound(SE_SYS_MAIN_TAB_UI_OPEN, 0.0f);
            m_Frame = 0;
            m_State = STATE_IN;
        }
        break;
    case STATE_IN:
        Move("N_all", static_cast<f32>(++m_Frame) / MOVE_FRAMES);
        if (m_Frame >= MOVE_FRAMES) {
            SetInputEnabled(true);
            m_State = STATE_SELECT;
        }
        break;
    case STATE_SELECT:
        UpdateSelect();
        if (m_State == STATE_SELECT) {
            UpdateNames();
        }
        break;
    case STATE_LEAVE:
        UpdateLeave();
        break;
    case STATE_COME:
        UpdateCome();
        break;
    case STATE_NUMBER:
        UpdateNumber();
        break;
    case STATE_MESSAGE:
        UpdateMessage();
        break;
    case STATE_HIDE:
    case STATE_OUT:
        Move("N_all", static_cast<f32>(--m_Frame) / MOVE_FRAMES);
        if (m_Frame > 0) {
            break;
        }
        KeepPlace();
        m_State = STATE_END;
        break;
    case STATE_END:
        StopSelf();
        return oml::framework::RESULT_SUCCESS;
    }
    m_Info.Update();
    if (m_Layout.m_IsAnimationChanged) {
        m_Layout.Animate();
    }
    return oml::framework::RESULT_SUCCESS;
}

oml::framework::Result BsLeafMenu::Draw()
{
    if (m_State != STATE_WAIT && m_State != STATE_END) {
        ssys::ma::lyt::LayoutMgr::Get()->Register(&m_Layout, true);
    }
    if (m_pNumberEntry != NULL) {
        m_Number.Draw();
    }
    m_Info.Draw();
    return oml::framework::RESULT_SUCCESS;
}

void BsLeafMenu::SetupButtons()
{
    const ButtonActionControl::Description desc = {
        m_File.GetReader(), &m_Layout, NULL, NULL, NULL, NULL, NULL, CURSOR_TIMER, NULL,
    };
    m_Control.Initialize(desc, NULL);
    PaneName hit, root;
    for (s32 i = 0; i < ROW_NUM; i++) {
        hit.format("B_row_%02d", i);
        root.format("N_row_%02d", i);
        m_Buttons[BUTTON_ROW + i].Setup(&m_Layout, hit.getCString(), root.getCString(), NULL, BUTTON_ROW + i, 0,
                                        SE_SYS_DECIDE);
        m_Buttons[BUTTON_ROW + i].SetFixedSize();
    }
    m_Buttons[BUTTON_INFO].Setup(&m_Layout, "B_info", "N_info", "P_info_sel", BUTTON_INFO, 0, SE_SYS_DECIDE);
    m_Buttons[BUTTON_INFO].SetImmediate(true);
    m_Buttons[BUTTON_OK].Setup(&m_Layout, "B_ok", "N_ok", "P_ok_sel", BUTTON_OK, 0, SE_SYS_DECIDE_L);
    m_Buttons[BUTTON_BACK].Setup(&m_Layout, "B_back", "N_back", "P_back_sel", BUTTON_BACK, BsMenuMgr::INPUT_B,
                                 SE_SYS_CANCEL);
    m_Buttons[BUTTON_MESSAGE].Setup(&m_Layout, "B_msgok", "N_msgok", "P_msgok_sel", BUTTON_MESSAGE,
                                    BsMenuMgr::INPUT_A | BsMenuMgr::INPUT_B, SE_SYS_DECIDE);
    m_Buttons[BUTTON_NO].Setup(&m_Layout, "B_msgno", "N_msgno", "P_msgno_sel", BUTTON_NO, BsMenuMgr::INPUT_B,
                               SE_SYS_CANCEL);
    m_Buttons[BUTTON_YES].Setup(&m_Layout, "B_msgyes", "N_msgyes", "P_msgyes_sel", BUTTON_YES, 0, SE_SYS_DECIDE_L);
    for (s32 i = BUTTON_MESSAGE; i <= BUTTON_YES; i++) {
        m_Buttons[i].SetEnabled(false);
    }
    for (s32 i = 0; i < BUTTON_NUM; i++) {
        m_Control.AddNode(&m_Buttons[i], false);
    }
    m_Control.SetFlags(ButtonActionControl::ENABLE_BUTTON_SHORTCUT | ButtonActionControl::DISABLED);
    ButtonActionControl::DisableHandCursor();
}

void BsLeafMenu::SetupTexts()
{
    m_Title.Setup(m_Layout.FindTextBox("T_title"));
    m_FolderTitle.Setup(m_Layout.FindTextBox("T_open"));
    m_Version.Setup(m_Layout.FindTextBox("T_version"));
    m_Version.Set(MESSAGE_FILE, LABEL_VERSION);
    m_Ok.Setup(m_Layout.FindTextBox("T_ok"));
    m_Ok.Set(MESSAGE_FILE, LABEL_OK);
    m_Back.Setup(m_Layout.FindTextBox("T_back"));
    for (s32 i = 0; i < ROW_NUM; i++) {
        m_Rows[i].Setup(&m_Layout, i);
    }
}

void BsLeafMenu::ShowLevel(bool isSelected)
{
    const Level& level = m_Levels[m_Depth];
    SetBoard(IsFolderPage());
    SetTitle(level.page->label);
    SetPageBackLabel();
    const bool isScrolling = GetLineNum() > ROW_NUM;
    SetVisible("N_scroll", isScrolling);
    for (s32 i = 0; i < ROW_NUM; i++) {
        m_Rows[i].SetWidth(isScrolling ? ROW_WIDTH_SCROLL : ROW_WIDTH);
        // (the bounce belongs to the line of the page before)
        m_Buttons[BUTTON_ROW + i].Rest();
    }
    m_Scroll.SetEntryNum(GetLineNum(), level.scroll);
    m_Selected = isSelected ? GetIndex(level.row) : INDEX_NONE;
    UpdateRows();
    SetFirstButton(BUTTON_ROW + level.row);
    ShowInfo();
    // (with the cursor keys the first line is selected at once)
    UpdateSelection();
}

void BsLeafMenu::SetBoard(bool isFolder)
{
    SetVisible("N_start", !isFolder);
    SetVisible("N_title", !isFolder);
    SetVisible("N_open", isFolder);
    SetVisible("N_holes", !isFolder);
    SetVisible("N_openholes", isFolder);
}

void BsLeafMenu::SetTitle(const char* label)
{
    // (only one of them is visible)
    const char* file = GetPlugin().messageFile;
    m_Title.Set(file, label, 0.0f, PLATE_TEXT_WIDTH);
    f32 width = m_Title.GetWidth() + PLATE_BORDER;
    if (width < PLATE_WIDTH) {
        width = PLATE_WIDTH;
    }
    m_Layout.FindPane("P_tag")->m_Size.width = width;
    m_Layout.FindPane("P_tag_sh")->m_Size.width = width;

    nw::lyt::Pane* text = m_Layout.FindPane("T_open");
    m_FolderTitle.Set(file, label, text->m_Translate.x, TAB_TEXT_WIDTH);
    width = m_FolderTitle.GetWidth() + TAB_BORDER;
    if (width < TAB_WIDTH) {
        width = TAB_WIDTH;
    }
    nw::lyt::Pane* tab = m_Layout.FindPane("N_opentab");
    const f32 center = TAB_LEFT + width * 0.5f;
    tab->SetTranslate(nn::math::VEC3(center, tab->m_Translate.y, 0.0f));
    text->SetTranslate(nn::math::VEC3(center, text->m_Translate.y, 0.0f));
    pane::SetPanelWidth(m_Layout, "N_opentab", width, "TC");
    m_Layout.m_IsAnimationChanged = 1;
}

void BsLeafMenu::SetBackLabel(const char* label, bool hasArrow)
{
    SetVisible("P_back_arr", hasArrow);
    nw::lyt::Pane* text = m_Layout.FindPane("T_back");
    text->SetTranslate(nn::math::VEC3(hasArrow ? BACK_TEXT_X : 0.0f, 0.0f, 0.0f));
    text->m_Size.width = hasArrow ? BACK_TEXT_WIDTH : CLOSE_TEXT_WIDTH;
    m_Back.Set(MESSAGE_FILE, label);
}

void BsLeafMenu::SetPageBackLabel()
{
    const bool isBack = m_Depth > 0;
    SetBackLabel(isBack ? LABEL_BACK : LABEL_CLOSE, isBack);
}

void BsLeafMenu::OpenPage(const Entry& page, s32 row)
{
    m_Levels[m_Depth].scroll = m_Scroll.GetScroll();
    m_Levels[m_Depth].row = row;
    m_Depth++;
    m_Levels[m_Depth].page = &page;
    m_Levels[m_Depth].scroll = 0;
    m_Levels[m_Depth].row = 0;
}

void BsLeafMenu::OpenFolder(const Entry& folder, s32 row)
{
    if (m_Depth + 1 >= FOLDER_DEPTH_MAX) {
        return;
    }
    OpenPage(folder, row);
    ShowLevel(false);
}

void BsLeafMenu::OpenChoice(const Entry& choice, s32 row)
{
    OpenPage(choice, row);
    const s32 value = entry::GetChoice(choice);
    // (with the value before it, so it is seen that the list goes on)
    s32 scroll = value - 1;
    if (scroll > GetLineNum() - ROW_NUM) {
        scroll = GetLineNum() - ROW_NUM;
    }
    if (scroll < 0) {
        scroll = 0;
    }
    m_Levels[m_Depth].scroll = scroll;
    m_Levels[m_Depth].row = value - scroll;
    ShowLevel(true);
}

void BsLeafMenu::DecideChoice(s32 row)
{
    const s32 value = GetIndex(row);
    if (value == INDEX_NONE) {
        return;
    }
    const Entry& choice = GetPage();
    if (value != entry::GetChoice(choice)) {
        entry::SetValue(choice, value);
    }
    GoBack();
}

void BsLeafMenu::GoBack()
{
    if (m_Depth == 0) {
        Close();
        return;
    }
    m_Depth--;
    ShowLevel(true);
}

void BsLeafMenu::Close()
{
    SetInputEnabled(false);
    m_Info.Hide();
    RestoreBackground();
    m_State = STATE_OUT;
}

s32 BsLeafMenu::GetLineNum() const
{
    // (a choice counts its values from 0)
    return IsChoicePage() ? GetPage().max + 1 : GetPage().entryNum;
}

s32 BsLeafMenu::GetIndex(s32 row) const
{
    const s32 index = m_Scroll.GetScroll() + row;
    return row >= 0 && row < ROW_NUM && index < GetLineNum() ? index : INDEX_NONE;
}

const Entry* BsLeafMenu::GetEntry(s32 row) const
{
    const s32 index = GetIndex(row);
    return index != INDEX_NONE && !IsChoicePage() ? &GetPage().entries[index] : NULL;
}

s32 BsLeafMenu::GetSelectedRow() const
{
    const s32 row = m_Selected - m_Scroll.GetScroll();
    return m_Selected != INDEX_NONE && row >= 0 && row < ROW_NUM ? row : INDEX_NONE;
}

const Entry* BsLeafMenu::GetSelectedEntry() const
{
    return m_Selected != INDEX_NONE && !IsChoicePage() ? &GetPage().entries[m_Selected] : NULL;
}

void BsLeafMenu::UpdateRows()
{
    m_ShownScroll = m_Scroll.GetScroll();
    for (s32 i = 0; i < ROW_NUM; i++) {
        const s32 index = GetIndex(i);
        const bool isEmpty = index == INDEX_NONE;
        LeafMenuButton& button = m_Buttons[BUTTON_ROW + i];
        button.SetShown(!isEmpty);
        m_Rows[i].SetEmpty(isEmpty);
        if (isEmpty) {
            continue;
        }
        if (IsChoicePage()) {
            m_Rows[i].ShowChoiceValue(GetPage(), index);
            button.SetImmediate(false);
            // (the whole line picks the value)
            button.SetOkLeft(LeafMenuButton::OK_EVERYWHERE);
        } else {
            const Entry& entry = GetPage().entries[index];
            button.SetOkLeft(m_Rows[i].ShowEntry(entry));
            // (what opens something else shows first that it was pressed)
            button.SetImmediate(entry.kind == Entry::KIND_SWITCH);
        }
    }
    ShowSelection();
}

void BsLeafMenu::Select(s32 index)
{
    if (index == m_Selected) {
        return;
    }
    m_Selected = index;
    ShowSelection();
    ShowInfo();
}

void BsLeafMenu::ShowSelection()
{
    for (s32 i = 0; i < ROW_NUM; i++) {
        m_Rows[i].SetSelected(i == GetSelectedRow());
    }
    m_Layout.m_IsAnimationChanged = 1;
}

void BsLeafMenu::UpdateNames()
{
    for (s32 i = 0; i < ROW_NUM; i++) {
        if (m_Rows[i].Update(i == GetSelectedRow())) {
            m_Layout.m_IsAnimationChanged = 1;
        }
    }
}

void BsLeafMenu::UpdateSelection()
{
    if (!m_Control.IsCurrentPressed()) {
        return;
    }
    const s32 button = m_Control.GetCurrent()->GetIndex();
    const s32 index = GetIndex(button - BUTTON_ROW);
    if (index == INDEX_NONE) {
        return;
    }
    Select(index);
    if (g_TouchState.isTouch) {
        // (the cursor keys go on from here)
        SetCursorStart(button);
    }
}

void BsLeafMenu::ShowInfo()
{
    const char* file = GetPlugin().messageFile;
    const Entry* selected = GetSelectedEntry();
    if (settings::g_MenuSettings.isInfoHidden) {
        m_Info.Hide();
    } else if (selected == NULL && m_Depth == 0) {
        // (nothing is selected yet)
        m_Info.Hide();
    } else {
        // (the values of a choice have the text of the choice)
        const Entry& entry = selected != NULL ? *selected : GetPage();
        if (entry.helpLabel != NULL) {
            m_Info.Show(file, entry.label, file, entry.helpLabel);
        } else {
            m_Info.Hide();
        }
    }
}

void BsLeafMenu::ToggleInfo()
{
    u8& isHidden = settings::g_MenuSettings.isInfoHidden;
    isHidden = !isHidden;
    if (!settings::SaveChanges()) {
        Diagnose(DIAGNOSE_SETTINGS);
    }
    SetInfoIcon();
    ShowInfo();
}

void BsLeafMenu::SetInfoIcon()
{
    const bool isHidden = settings::g_MenuSettings.isInfoHidden != 0;
    SetVisible("N_info_on", !isHidden);
    SetVisible("N_info_off", isHidden);
    m_Layout.m_IsAnimationChanged = 1;
}

void BsLeafMenu::UpdateSelect()
{
    if (!m_Control.IsSelectOkOngoing() && OpenMessage()) {
        return;
    }
    // the button that opens the menu closes it from every page
    if (!m_Control.IsSelectOkOngoing() && IsOpenTrig()) {
        SoundMgr::PlaySound(SE_SYS_CANCEL, 0.0f);
        Close();
        return;
    }
    TakeCursor();
    // (one button at a time)
    if (!m_Control.IsSelectOkOngoing() && ScrollByCursor()) {
        return;
    }
    m_Control.Update();
    if (m_Control.IsSelectOkDone()) {
        const s32 button = m_Control.GetPressedIndex();
        m_Control.UnselectActive();
        m_Control.Reset();
        Decide(button);
        return;
    }
    if (m_Control.IsSelectOkOngoing()) {
        return;
    }
    UpdateCursor();
    UpdateSelection();
    if (GetLineNum() > ROW_NUM) {
        if (m_Scroll.Update()) {
            m_Layout.m_IsAnimationChanged = 1;
        }
        if (m_Scroll.GetScroll() != m_ShownScroll) {
            // (by touch: the selected line can move away)
            if (GetSelectedRow() == INDEX_NONE) {
                Select(INDEX_NONE);
            }
            UpdateRows();
        }
    }
    if (BsMenuMgr::s_pInstance->IsPressed(BsMenuMgr::INPUT_X)) {
        SoundMgr::PlaySound(SE_SYS_DECIDE, 0.0f);
        ToggleInfo();
    }
}

bool BsLeafMenu::ScrollByCursor()
{
    const BsMenuMgr* mgr = BsMenuMgr::s_pInstance;
    const ButtonActionNode* current = m_Control.GetCurrent();
    if (g_TouchState.isTouch || g_TouchState.prevIsTouch || mgr->m_HandMode == 0 || mgr->m_HandGrabTimer != CURSOR_TIMER ||
        current == NULL || m_Control.IsSelectOkOngoing() || m_Control.IsSelectOkDone()) {
        return false;
    }
    s32 step = 0;
    const s32 lastRow = (GetLineNum() < ROW_NUM ? GetLineNum() : ROW_NUM) - 1;
    if (current->GetIndex() == BUTTON_ROW + lastRow && m_Control.IsNextPressed()) {
        step = 1;
    } else if (current->GetIndex() == BUTTON_ROW && m_Control.IsPrevPressed()) {
        step = -1;
    }
    if (step == 0) {
        return false;
    }
    // (the keys stay in the list, so only one thing is selected: the buttons below it have keys of their own, B and X)
    if (GetLineNum() > ROW_NUM && m_Scroll.Move(step)) {
        UpdateRows();
        UpdateSelection();
    }
    return true;
}

void BsLeafMenu::TakeCursor()
{
    BsMenuMgr* mgr = BsMenuMgr::s_pInstance;
    const bool hasCursor = mgr->m_HandMode != 0 && mgr->m_HandGrabTimer == CURSOR_TIMER && m_Control.HasCurrent();
    if (GetSelectedRow() == INDEX_NONE || hasCursor || g_TouchState.isTouch || g_TouchState.prevIsTouch ||
        m_Control.IsSelectOkOngoing() ||
        (!m_Control.IsNextPressed() && !m_Control.IsPrevPressed() && !mgr->IsPressed(BsMenuMgr::INPUT_A))) {
        return;
    }
    mgr->m_HandMode = 1;
    mgr->m_HandGrabTimer = CURSOR_TIMER;
    SetFirstButton(BUTTON_ROW + GetSelectedRow());
}

void BsLeafMenu::UpdateCursor()
{
    // after a touch beside the buttons no button is current, and the cursor keys would do nothing: they start again
    BsMenuMgr* mgr = BsMenuMgr::s_pInstance;
    if (!g_TouchState.isTouch && !m_Control.HasCurrent() && mgr->m_HandMode != 0 && mgr->m_HandGrabTimer == CURSOR_TIMER) {
        mgr->m_HandMode = 0;
    }
}

void BsLeafMenu::Decide(s32 button)
{
    m_Layout.m_IsAnimationChanged = 1;
    if (button == BUTTON_BACK) {
        GoBack();
    } else if (button >= BUTTON_ROW && button < BUTTON_ROW + ROW_NUM) {
        DecideEntry(button - BUTTON_ROW);
    } else if (button == BUTTON_INFO) {
        ToggleInfo();
        // (the cursor keys go on in the list)
        SetFirstButton(BUTTON_ROW + (GetSelectedRow() != INDEX_NONE ? GetSelectedRow() : 0));
    }
}

void BsLeafMenu::DecideEntry(s32 row)
{
    if (IsChoicePage()) {
        DecideChoice(row);
        return;
    }
    const Entry* entry = GetEntry(row);
    if (entry == NULL) {
        return;
    }
    Select(GetIndex(row));
    if (!m_Buttons[BUTTON_ROW + row].IsPressedOk()) {
        // (the name was touched)
        SetFirstButton(BUTTON_ROW + row);
        return;
    }
    switch (entry->kind) {
    case Entry::KIND_SWITCH:
        entry::SetValue(*entry, entry::GetValue(*entry) == 0);
        UpdateRows();
        SetFirstButton(BUTTON_ROW + row);
        break;
    case Entry::KIND_CHOICE:
        OpenChoice(*entry, row);
        break;
    case Entry::KIND_BUTTON:
        if (entry->confirmLabel != NULL) {
            OpenQuestion(*entry);
            break;
        }
        m_Answer = entry::Press(*entry);
        UpdateRows();
        SetFirstButton(BUTTON_ROW + row);
        break;
    case Entry::KIND_NUMBER:
        OpenNumber(*entry, row);
        break;
    case Entry::KIND_FOLDER:
        OpenFolder(*entry, row);
        break;
    case Entry::KIND_TEXT:
        OpenText(*entry);
        break;
    }
}

void BsLeafMenu::SetMode(Mode mode)
{
    const bool isLines = mode == MODE_LINES;
    const bool isNumber = mode == MODE_NUMBER;
    m_Buttons[BUTTON_INFO].SetShown(isLines);
    if (!isLines) {
        for (s32 i = 0; i < ROW_NUM; i++) {
            m_Buttons[BUTTON_ROW + i].SetShown(false);
        }
    }
    m_Buttons[BUTTON_OK].SetShown(!isLines);
    SetVisible("N_input", isNumber);
    SetVisible("N_holes", isLines && !IsFolderPage());
    SetVisible("N_openholes", isLines && IsFolderPage());
    SetVisible("N_scroll", isLines && GetLineNum() > ROW_NUM);
    // the entries: touch and the cursor keys from button to button (as ItemSelectWindow); the number pad: touch and the
    // hand that the Circle Pad moves (as BsMenuNumberInput)
    m_Control.m_Flags2 = ButtonActionControl::ENABLE_TOUCH | ButtonActionControl::ENABLE_NODE_SHORTCUT |
                         (isNumber ? ButtonActionControl::ENABLE_CURSOR : ButtonActionControl::ENABLE_CURSOR_PERMANENT);
    m_Control.SetFlags(ButtonActionControl::FLAG_100, !isNumber);
    if (isNumber) {
        m_Control.SetCursor(false);
        m_Control.m_CursorInput = m_Number.GetCursorInput();
    } else {
        m_Control.InitializeCursor(true);
    }
    ButtonActionControl::DisableHandCursor();
    m_Layout.m_IsAnimationChanged = 1;
}

void BsLeafMenu::SetInputEnabled(bool isEnabled)
{
    m_Control.SetFlags(ButtonActionControl::DISABLED, !isEnabled);
    if (!isEnabled) {
        ButtonActionControl::DisableHandCursor();
    }
}

void BsLeafMenu::OpenText(const Entry& entry)
{
    m_pTextEntry = &entry;
    SetInputEnabled(false);
    m_Info.Hide();
    m_State = STATE_HIDE;
}

void BsLeafMenu::KeepPlace()
{
    const s32 row = GetSelectedRow();
    m_Levels[m_Depth].scroll = m_Scroll.GetScroll();
    m_Levels[m_Depth].row = row != INDEX_NONE ? row : 0;
    for (s32 i = 0; i <= m_Depth; i++) {
        s_Place.levels[i] = m_Levels[i];
    }
    s_Place.depth = m_Depth;
    s_Place.isSelected = row != INDEX_NONE;
    s_Place.isKept = true;
    s_pRequestedText = m_pTextEntry;
}

bool BsLeafMenu::RestorePlace()
{
    if (!s_Place.isKept) {
        return false;
    }
    m_Depth = s_Place.depth;
    for (s32 i = 0; i <= m_Depth; i++) {
        m_Levels[i] = s_Place.levels[i];
    }
    return s_Place.isSelected;
}

const Entry* BsLeafMenu::TakeTextEntry()
{
    const Entry* entry = s_pRequestedText;
    s_pRequestedText = NULL;
    return entry;
}

void BsLeafMenu::OpenNumber(const Entry& entry, s32 row)
{
    m_OpenRow = row;
    m_pNextNumber = &entry;
    StartLeave();
}

void BsLeafMenu::StartLeave()
{
    SetInputEnabled(false);
    m_Frame = LEAVE_FRAMES;
    m_State = STATE_LEAVE;
}

void BsLeafMenu::UpdateLeave()
{
    MoveBoard(static_cast<f32>(--m_Frame) / LEAVE_FRAMES);
    if (m_Frame > 0) {
        return;
    }
    // (below the screen: what is on the board can change)
    if (m_pNextNumber != NULL) {
        m_pNumberEntry = m_pNextNumber;
        m_pNextNumber = NULL;
        ShowNumber(*m_pNumberEntry);
    } else {
        m_Number.EndClose();
        m_pNumberEntry = NULL;
        ReturnToLines();
    }
    m_State = STATE_COME;
}

void BsLeafMenu::UpdateCome()
{
    if (m_Frame < MOVE_FRAMES) {
        m_Frame++;
    }
    MoveBoard(static_cast<f32>(m_Frame) / MOVE_FRAMES);
    if (m_Frame < MOVE_FRAMES || m_Number.IsMoving()) {
        return;
    }
    SetInputEnabled(true);
    m_State = m_pNumberEntry != NULL ? STATE_NUMBER : STATE_SELECT;
}

void BsLeafMenu::MoveBoard(f32 rate)
{
    const f32 y = Move("N_board", rate);
    if (m_pNumberEntry != NULL) {
        m_Number.Update();
        m_Number.MoveWith(y);
    }
}

void BsLeafMenu::ShowNumber(const Entry& entry)
{
    SetMode(MODE_NUMBER);
    SetTitle(entry.label);
    SetBackLabel(LABEL_BACK, true);
    m_Number.Open(entry);
    m_Number.MoveWith(-BOARD_DISTANCE);
}

void BsLeafMenu::UpdateNumber()
{
    // (as BsMenuNumberInput: no other button while a digit is pressed)
    if (!m_Number.IsPressing()) {
        m_Control.Update();
    }
    if (m_Control.IsSelectOkOngoing()) {
        m_Number.Disable();
    }
    m_Number.Update();
    if (!m_Control.IsSelectOkDone()) {
        return;
    }
    const s32 button = m_Control.GetPressedIndex();
    m_Control.UnselectActive();
    m_Control.Reset();
    if (button == BUTTON_OK) {
        entry::SetValue(*m_pNumberEntry, m_Number.GetValue());
    }
    m_Number.Close();
    StartLeave();
}

void BsLeafMenu::ReturnToLines()
{
    SetMode(MODE_LINES);
    m_Levels[m_Depth].scroll = m_Scroll.GetScroll();
    m_Levels[m_Depth].row = m_OpenRow;
    ShowLevel(true);
}

void BsLeafMenu::OpenQuestion(const Entry& entry)
{
    m_pQuestion = &entry;
    m_HasCursor = BsMenuMgr::s_pInstance->m_HandMode != 0;
    m_Message.OpenQuestion(GetPlugin().messageFile, entry);
    ShowMessageButtons();
}

bool BsLeafMenu::OpenMessage()
{
    if (settings::TakeError()) {
        m_Message.Open(MESSAGE_FILE, Error(LABEL_NOT_SAVED));
    } else if (m_Answer.label != NULL) {
        m_Message.Open(GetPlugin().messageFile, m_Answer);
        m_Answer = NULL;
    } else {
        return false;
    }
    m_Control.UnselectActive();
    ShowMessageButtons();
    return true;
}

void BsLeafMenu::ShowMessageButtons()
{
    SetInputEnabled(false);
    for (s32 i = 0; i < BUTTON_MESSAGE; i++) {
        m_Buttons[i].SetEnabled(false);
    }
    const bool isQuestion = m_pQuestion != NULL;
    m_Buttons[BUTTON_MESSAGE].SetShown(!isQuestion);
    m_Buttons[BUTTON_NO].SetShown(isQuestion);
    m_Buttons[BUTTON_YES].SetShown(isQuestion);
    m_State = STATE_MESSAGE;
}

void BsLeafMenu::UpdateMessage()
{
    const bool wasMoving = m_Message.IsMoving();
    m_Message.Update();
    if (m_pQuestion != NULL && m_Message.IsOpen() && !wasMoving) {
        MoveInQuestion();
    }
    m_Control.Update();
    if (m_Control.IsSelectOkDone()) {
        const s32 button = m_Control.GetPressedIndex();
        m_Control.UnselectActive();
        m_Control.Reset();
        DecideMessage(button);
    } else if (wasMoving && !m_Message.IsMoving()) {
        if (!m_Message.IsOpen()) {
            CloseMessage();
            return;
        }
        SetInputEnabled(true);
        if (m_pQuestion != NULL) {
            if (m_HasCursor) {
                BsMenuMgr::s_pInstance->m_HandMode = 1;
                BsMenuMgr::s_pInstance->m_HandGrabTimer = CURSOR_TIMER;
            }
            // (pressing A twice by mistake changes nothing)
            SetFirstButton(BUTTON_NO);
        }
    }
}

void BsLeafMenu::MoveInQuestion()
{
    if (g_TouchState.isTouch || m_Control.IsSelectOkOngoing()) {
        return;
    }
    UpdateCursor();
    // (the buttons are side by side, the control only knows up and down)
    BsMenuMgr* mgr = BsMenuMgr::s_pInstance;
    const bool isLeft = mgr->IsPressed(BsMenuMgr::INPUT_DPAD_LEFT);
    if (isLeft || mgr->IsPressed(BsMenuMgr::INPUT_DPAD_RIGHT)) {
        mgr->m_HandMode = 1;
        mgr->m_HandGrabTimer = CURSOR_TIMER;
        SetFirstButton(isLeft ? BUTTON_NO : BUTTON_YES);
    }
}

void BsLeafMenu::DecideMessage(s32 button)
{
    if (button == BUTTON_YES) {
        // (its message comes when the question is away)
        m_Answer = entry::Press(*m_pQuestion);
    }
    m_pQuestion = NULL;
    SetInputEnabled(false);
    m_Message.Close();
}

void BsLeafMenu::CloseMessage()
{
    for (s32 i = BUTTON_MESSAGE; i <= BUTTON_YES; i++) {
        m_Buttons[i].SetEnabled(false);
    }
    m_Buttons[BUTTON_INFO].SetEnabled(true);
    m_Buttons[BUTTON_BACK].SetEnabled(true);
    // (and those of the lines)
    UpdateRows();
    SetInputEnabled(true);
    SetFirstButton(BUTTON_ROW + (GetSelectedRow() != INDEX_NONE ? GetSelectedRow() : 0));
    m_State = STATE_SELECT;
}

void BsLeafMenu::SetCursorStart(s32 button)
{
    // (this index counts only the buttons that are shown)
    s32 index = 0;
    for (s32 i = 0; i < button; i++) {
        if (m_Buttons[i].IsActivated()) {
            index++;
        }
    }
    m_Control.m_CurrentIndex = index;
    BsMenuMgr::s_pInstance->m_CurrentActionNodeIndex = index;
}

void BsLeafMenu::SetFirstButton(s32 button)
{
    SetCursorStart(button);
    if (BsMenuMgr::s_pInstance->m_HandMode != 0) {
        // (without a button the cursor keys do nothing)
        m_Control.SelectByIndex(button);
    }
}

void BsLeafMenu::RestoreBackground()
{
    if (m_IsBgChanged && BsMenuBg::s_pInstance != NULL) {
        BsMenuBg::s_pInstance->ChangeBg(BsMenuTab::TAB_BACK);
    }
    m_IsBgChanged = false;
}

f32 BsLeafMenu::Move(const char* pane, f32 rate)
{
    // (fast at first, slow at the end)
    const f32 rest = 1.0f - rate;
    const f32 y = -BOARD_DISTANCE * rest * rest;
    m_Layout.FindPane(pane)->SetTranslate(nn::math::VEC3(0.0f, y, 0.0f));
    m_Layout.m_IsAnimationChanged = 1;
    return y;
}

void BsLeafMenu::SetVisible(const char* pane, bool isVisible)
{
    pane::SetVisible(m_Layout, pane, isVisible);
}
} // namespace menu
} // namespace leaf
