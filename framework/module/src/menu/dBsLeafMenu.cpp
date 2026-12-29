#include "menu/dBsLeafMenu.h"

#include "Bs/dBsMenuMgr.h"
#include "dDiagnose.h"
#include "dRomFile.h"
#include "leaf/dPainter.h"
#include "menu/dLeafMenuEntry.h"
#include "menu/dLeafMenuInput.h"
#include "menu/dLeafMenuLabel.h"
#include "menu/dLeafMenuPane.h"
#include "nw/lyt/lyt_Pane.h"
#include "Other/dTouchState.h"
#include "settings/dSettings.h"
#include "sead/seadFixedSafeString.h"
#include "sead/seadHeapMgr.h"
#include "sead/seadNew.h"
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

// the board goes faster when it makes room for the number pad
const s32 LEAVE_FRAMES = 6;

// the distance of the lines in the layout
const f32 ROW_SPACE = 39.0f;
const f32 SCROLL_HALF_LENGTH = 61.0f;
// all lines of a page go up to the scroll bar, or to the edge of the board when there is none
const f32 ROW_WIDTH = 288.0f;
const f32 ROW_WIDTH_SCROLL = 263.0f;
// the tab of a folder: its place grows with the title
const f32 TAB_LEFT = -156.0f;
const f32 TAB_WIDTH = 180.0f;
const f32 TAB_BORDER = 28.0f;
const f32 TAB_TEXT_WIDTH = 228.0f; // (the version is beside it)
const s32 TALK_ALIGNMENT = 4;

typedef sead::FixedSafeString<17> PaneName;
} // namespace

BsLeafMenu* BsLeafMenu::s_pInstance = NULL;
BsLeafMenu::Place BsLeafMenu::s_Place;
const Entry* BsLeafMenu::s_pNextEntry = NULL;
Message BsLeafMenu::s_Closing = NULL;

BsLeafMenu::BsLeafMenu()
    : BsLeafBoard(m_Buttons, BUTTON_NUM), m_Scroll(ROW_NUM), m_pTalk(NULL), m_State(STATE_WAIT), m_Depth(0), m_ShownScroll(0),
      m_Selected(INDEX_NONE), m_Answer(NULL), m_TalkNext(NULL), m_IsTalkShown(false), m_Closing(NULL),
      m_pNextNumber(NULL), m_pNumberEntry(NULL), m_pNextEntry(NULL), m_OpenRow(0)
{
    s_pInstance = this;
}

BsLeafMenu::~BsLeafMenu()
{
    delete m_pTalk;
    s_pInstance = NULL;
}

oml::framework::Result BsLeafMenu::Initialize()
{
    // (the heap of the menus, as BsMenuMgr::UpdateRequest)
    sead::ScopedCurrentHeapSetter setter(ssys::ma::lyt::GetAllocator()->m_pHeap);
    const game::LayoutFile::State state = ReadBoard(LAYOUT_ARCHIVE);
    const game::LayoutFile::State infoState = m_Info.Read();
    const bool isNumberRead = m_Number.Read();
    if (state == game::LayoutFile::STATE_LOADING || infoState == game::LayoutFile::STATE_LOADING || !isNumberRead) {
        return oml::framework::RESULT_RETRY;
    }
    if (state == game::LayoutFile::STATE_ERROR || infoState == game::LayoutFile::STATE_ERROR ||
        !BuildBoard(LAYOUT_NAME) || !m_Info.Build()) {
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
    SetupBoard();
    m_Scroll.Setup(m_Layout.FindPane("N_scroll"), ROW_SPACE, SCROLL_HALF_LENGTH);
    SetupButtons();
    SetupTexts();
    m_Levels[0].page = &GetPlugin().root;
    m_Levels[0].scroll = 0;
    m_Levels[0].row = 0;
    m_Levels[0].isPick = false;
    SetVisible("P_talk_black", false);
    SetMode(MODE_LINES);
    const bool isSelected = RestorePlace();
    SetInfoIcon();
    ShowLevel(isSelected);
    OpenDrawings();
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
        if (IsScreenFree()) {
            ShowBackground();
            m_State = STATE_IN;
        }
        break;
    case STATE_IN:
        if (MoveIn()) {
            m_Cursor.SetEnabled(true);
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
        if (m_Dialog.Update()) {
            m_Answer = entry::Call(m_Dialog.TakeNext());
            CloseMessage();
        }
        break;
    case STATE_TALK:
        UpdateTalk();
        break;
    case STATE_HIDE:
    case STATE_OUT:
        if (MoveOut()) {
            KeepPlace();
            m_State = STATE_END;
        }
        break;
    case STATE_END:
        StopSelf();
        return oml::framework::RESULT_SUCCESS;
    }
    m_Drawings.Update(LeafMenuDrawings::NONE);
    m_Info.Update();
    if (m_pTalk != NULL) {
        m_pTalk->Update();
    }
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
    if (m_pTalk != NULL) {
        m_pTalk->Draw();
    }
    return oml::framework::RESULT_SUCCESS;
}

void BsLeafMenu::OpenDrawings()
{
    const Entry* entry = entry::FindDrawings(GetPlugin().root);
    if (entry == NULL || LeafMenuDrawings::IsFileComplete(*entry)) {
        return;
    }
    m_Drawings.Open(*entry);
    if (LeafMenuDrawings::IsFileComplete(*entry)) {
        m_Drawings.Close();
    }
}

void BsLeafMenu::SetupButtons()
{
    BeginButtons();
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
    m_Buttons[BUTTON_SHIELD].Setup(&m_Layout, "B_shield", "N_shield", "P_shield_sel", BUTTON_SHIELD, BsMenuMgr::INPUT_Y,
                                   SE_SYS_DECIDE);
    m_Buttons[BUTTON_OK].Setup(&m_Layout, "B_ok", "N_ok", "P_ok_sel", BUTTON_OK, 0, SE_SYS_DECIDE_L);
    m_Buttons[BUTTON_BACK].Setup(&m_Layout, "B_back", "N_back", "P_back_sel", BUTTON_BACK, BsMenuMgr::INPUT_B,
                                 SE_SYS_CANCEL);
    EndButtons();
}

void BsLeafMenu::SetupTexts()
{
    m_FolderTitle.Setup(m_Layout.FindTextBox("T_open"));
    m_Version.Setup(m_Layout.FindTextBox("T_version"));
    m_Version.Set(MESSAGE_FILE, LABEL_VERSION);
    m_Ok.Setup(m_Layout.FindTextBox("T_ok"));
    m_Ok.Set(MESSAGE_FILE, LABEL_OK);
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
    ShowShield();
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
    m_Cursor.SetFirst(BUTTON_ROW + level.row);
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
    SetPlate(file, label);

    nw::lyt::Pane* text = m_Layout.FindPane("T_open");
    m_FolderTitle.Set(file, label, text->m_Translate.x, TAB_TEXT_WIDTH);
    f32 width = m_FolderTitle.GetWidth() + TAB_BORDER;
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
    m_Levels[m_Depth].isPick = false;
}

void BsLeafMenu::OpenFolder(const Entry& folder, s32 row)
{
    if (m_Depth + 1 >= FOLDER_DEPTH_MAX) {
        return;
    }
    OpenPage(folder, row);
    ShowLevel(false);
}

void BsLeafMenu::OpenChoice(const Entry& choice, s32 row, bool isPick)
{
    OpenPage(choice, row);
    m_Levels[m_Depth].isPick = isPick;
    const s32 current = entry::GetChoice(choice);
    const s32 value = current != CHOICE_NONE ? current : 0;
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
    ShowLevel(current != CHOICE_NONE);
}

void BsLeafMenu::DecideChoice(s32 row)
{
    const s32 value = GetIndex(row);
    if (value == INDEX_NONE) {
        return;
    }
    const Entry& choice = GetPage();
    if (value != entry::GetChoice(choice)) {
        // (its message comes when the list is away)
        m_Answer = entry::SetValue(choice, value);
    }
    GoBack();
}

void BsLeafMenu::GoBack()
{
    if (m_Depth == 0) {
        Close();
        return;
    }
    // (no line has opened the protection)
    const bool isSelected = !IsProtectionPage();
    m_Depth--;
    ShowLevel(isSelected);
}

void BsLeafMenu::Close()
{
    m_Cursor.SetEnabled(false);
    m_Info.Hide();
    RestoreBackground();
    m_State = STATE_OUT;
}

bool BsLeafMenu::IsProtectionPage() const
{
    return &GetPage() == &GetPlugin().protection;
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
        m_Cursor.SetStart(button);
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

void BsLeafMenu::ShowShield()
{
    const Entry& protection = GetPlugin().protection;
    const bool isSafe = entry::IsAllOn(protection);
    m_Buttons[BUTTON_SHIELD].SetShown(m_Depth == 0 && protection.entryNum > 0);
    SetVisible("N_safe", isSafe);
    SetVisible("N_warn", !isSafe);
}

void BsLeafMenu::UpdateSelect()
{
    if (!m_Control.IsSelectOkOngoing() && OpenAnswer()) {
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
    const s32 button = m_Cursor.TakePressed();
    if (button != LeafMenuCursor::BUTTON_NONE) {
        Decide(button);
        return;
    }
    if (m_Control.IsSelectOkOngoing()) {
        return;
    }
    m_Cursor.Restart();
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
    if (g_TouchState.isTouch || g_TouchState.prevIsTouch || mgr->m_HandMode == 0 || mgr->m_HandGrabTimer != LeafMenuCursor::TIMER ||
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
    if (GetSelectedRow() == INDEX_NONE || m_Cursor.IsShown() || g_TouchState.isTouch || g_TouchState.prevIsTouch ||
        m_Control.IsSelectOkOngoing() ||
        (!m_Control.IsNextPressed() && !m_Control.IsPrevPressed() && !BsMenuMgr::s_pInstance->IsPressed(BsMenuMgr::INPUT_A))) {
        return;
    }
    m_Cursor.Focus(BUTTON_ROW + GetSelectedRow());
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
        m_Cursor.SetFirst(BUTTON_ROW + (GetSelectedRow() != INDEX_NONE ? GetSelectedRow() : 0));
    } else if (button == BUTTON_SHIELD) {
        OpenFolder(GetPlugin().protection, 0);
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
        m_Cursor.SetFirst(BUTTON_ROW + row);
        return;
    }
    switch (entry->kind) {
    case Entry::KIND_SWITCH:
        m_Answer = entry::SetValue(*entry, entry::GetValue(*entry) == 0);
        UpdateRows();
        m_Cursor.SetFirst(BUTTON_ROW + row);
        break;
    case Entry::KIND_CHOICE:
        OpenChoice(*entry, row, false);
        break;
    case Entry::KIND_BUTTON:
        if (entry->confirmLabel != NULL) {
            OpenConfirm(*entry);
            break;
        }
        m_Answer = entry::Press(*entry);
        UpdateRows();
        m_Cursor.SetFirst(BUTTON_ROW + row);
        break;
    case Entry::KIND_NUMBER:
        OpenNumber(*entry, row);
        break;
    case Entry::KIND_FOLDER:
        OpenFolder(*entry, row);
        break;
    case Entry::KIND_PAINTER:
        m_Answer = entry->painter->check();
        if (!m_Answer.IsNone()) {
            m_Cursor.SetFirst(BUTTON_ROW + row);
            break;
        }
        OpenWindow(*entry);
        break;
    case Entry::KIND_TEXT:
    case Entry::KIND_CATALOG:
        OpenWindow(*entry);
        break;
    }
}

void BsLeafMenu::SetMode(Mode mode)
{
    const bool isLines = mode == MODE_LINES;
    const bool isNumber = mode == MODE_NUMBER;
    m_Buttons[BUTTON_INFO].SetShown(isLines);
    m_Buttons[BUTTON_SHIELD].SetShown(false); // (ShowLevel)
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

void BsLeafMenu::OpenWindow(const Entry& entry)
{
    m_pNextEntry = &entry;
    m_Cursor.SetEnabled(false);
    m_Info.Hide();
    m_State = STATE_HIDE;
}

void BsLeafMenu::KeepPlace()
{
    const s32 row = GetSelectedRow();
    m_Levels[m_Depth].scroll = m_Scroll.GetScroll();
    m_Levels[m_Depth].row = row != INDEX_NONE ? row : 0;
    bool isSelected = row != INDEX_NONE;
    // (the list of a message only makes sense after the message)
    while (m_Levels[m_Depth].isPick) {
        m_Depth--;
        isSelected = true;
    }
    for (s32 i = 0; i <= m_Depth; i++) {
        s_Place.levels[i] = m_Levels[i];
    }
    s_Place.depth = m_Depth;
    s_Place.isSelected = isSelected;
    s_Place.isKept = true;
    s_pNextEntry = m_pNextEntry;
    s_Closing = m_Closing;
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

const Entry* BsLeafMenu::TakeNextEntry()
{
    const Entry* entry = s_pNextEntry;
    s_pNextEntry = NULL;
    return entry;
}

Message BsLeafMenu::TakeClosing()
{
    const Message closing = s_Closing;
    s_Closing = NULL;
    return closing;
}

void BsLeafMenu::OpenNumber(const Entry& entry, s32 row)
{
    m_OpenRow = row;
    m_pNextNumber = &entry;
    StartLeave();
}

void BsLeafMenu::StartLeave()
{
    m_Cursor.SetEnabled(false);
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
    m_Cursor.SetEnabled(true);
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
    const s32 button = m_Cursor.TakePressed();
    if (button == LeafMenuCursor::BUTTON_NONE) {
        return;
    }
    if (button == BUTTON_OK) {
        // (its message comes when the lines are back)
        m_Answer = entry::SetValue(*m_pNumberEntry, m_Number.GetValue());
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

void BsLeafMenu::OpenConfirm(const Entry& entry)
{
    // (the button for yes has the name of the entry: easier to understand than "OK")
    OpenBubble(GetPlugin().messageFile, Question(entry.confirmLabel, entry.label, entry.press), false);
}

bool BsLeafMenu::OpenAnswer()
{
    if (settings::TakeError()) {
        m_Control.UnselectActive();
        OpenBubble(MESSAGE_FILE, Error(LABEL_NOT_SAVED), true);
        return true;
    }
    if (m_Answer.IsNone()) {
        return false;
    }
    const Message answer = m_Answer;
    m_Answer = NULL;
    m_Control.UnselectActive();
    switch (answer.kind) {
    case Message::KIND_PICK:
        OpenChoice(*answer.choice, GetSelectedRow() != INDEX_NONE ? GetSelectedRow() : 0, true);
        break;
    case Message::KIND_TALK:
        OpenTalk(answer);
        break;
    case Message::KIND_CLOSE:
        m_Closing = answer;
        Close();
        break;
    default:
        OpenBubble(GetPlugin().messageFile, answer, true);
        break;
    }
    return true;
}

void BsLeafMenu::OpenBubble(const char* file, const Message& message, bool canUndo)
{
    m_Dialog.Open(file, message, canUndo);
    m_State = STATE_MESSAGE;
}

void BsLeafMenu::CloseMessage()
{
    m_Buttons[BUTTON_INFO].SetEnabled(true);
    m_Buttons[BUTTON_BACK].SetEnabled(true);
    ShowShield();
    m_Control.InitializeCursor(true);
    // (and those of the lines)
    UpdateRows();
    m_Cursor.SetEnabled(true);
    m_Cursor.SetFirst(BUTTON_ROW + (GetSelectedRow() != INDEX_NONE ? GetSelectedRow() : 0));
    m_State = STATE_SELECT;
}

void BsLeafMenu::OpenTalk(const Message& message)
{
    // (the talk needs the memory)
    m_Drawings.Close();
    m_TalkNext = message.next;
    m_IsTalkShown = false;
    m_Cursor.SetEnabled(false);
    for (s32 i = 0; i < BUTTON_NUM; i++) {
        m_Buttons[i].SetEnabled(false);
    }
    m_Info.Hide();
    {
        sead::Heap* heap = ssys::ma::lyt::GetAllocator()->m_pHeap;
        sead::ScopedCurrentHeapSetter setter(heap);
        if (m_pTalk == NULL) {
            m_pTalk = new (heap, TALK_ALIGNMENT, std::nothrow_t()) LeafMenuTalk();
        }
    }
    if (m_pTalk == NULL) {
        Diagnose(DIAGNOSE_MEMORY);
        m_Answer = entry::Call(m_TalkNext);
        CloseMessage();
        return;
    }
    m_pTalk->Open(*message.talk);
    m_State = STATE_TALK;
}

void BsLeafMenu::UpdateTalk()
{
    if (!m_IsTalkShown) {
        const LeafMenuTalk::State state = m_pTalk->GetState();
        if (state == LeafMenuTalk::STATE_ERROR) {
            CloseTalk();
        } else if (state == LeafMenuTalk::STATE_READY) {
            // (behind the two buttons of the talk the board gets dark)
            SetVisible("P_talk_black", true);
            SetVisible("N_info", false);
            SetVisible("N_shield", false);
            m_Buttons[BUTTON_OK].SetInput(BsMenuMgr::INPUT_A | BsMenuMgr::INPUT_B);
            m_Buttons[BUTTON_OK].SetSeOk(SE_SYS_WIN_TEXT_PAGE_INC);
            m_Buttons[BUTTON_BACK].SetInput(0);
            m_Cursor.BeginSideways();
            m_IsTalkShown = true;
            ShowTalkPage();
            m_Cursor.SetEnabled(true);
        }
        return;
    }
    m_Cursor.MoveSideways(BUTTON_BACK, BUTTON_OK);
    // (the key of a button comes before the cursor: A would never skip)
    const bool isOnSkip = m_Control.GetCurrent() == &m_Buttons[BUTTON_BACK];
    m_Buttons[BUTTON_OK].SetInput(isOnSkip ? BsMenuMgr::INPUT_B : BsMenuMgr::INPUT_A | BsMenuMgr::INPUT_B);
    m_Control.Update();
    const s32 button = m_Cursor.TakePressed();
    if (button == LeafMenuCursor::BUTTON_NONE) {
        return;
    }
    if (button == BUTTON_OK && m_pTalk->IsWriting()) {
        m_pTalk->FinishPage();
    } else if (button == BUTTON_OK && !m_pTalk->IsLastPage()) {
        m_pTalk->NextPage();
        ShowTalkPage();
    } else {
        CloseTalk();
    }
}

void BsLeafMenu::ShowTalkPage()
{
    const bool isLast = m_pTalk->IsLastPage();
    m_Ok.Set(MESSAGE_FILE, isLast ? LABEL_OK : LABEL_NEXT);
    SetBackLabel(LABEL_SKIP, false);
    m_Buttons[BUTTON_OK].SetShown(true);
    // (on the last page there is nothing to skip)
    m_Buttons[BUTTON_BACK].SetShown(!isLast);
    m_Layout.m_IsAnimationChanged = 1;
}

void BsLeafMenu::CloseTalk()
{
    m_pTalk->Close();
    m_Cursor.SetEnabled(false);
    SetVisible("P_talk_black", false);
    SetVisible("N_info", true);
    m_Buttons[BUTTON_OK].SetInput(0);
    m_Buttons[BUTTON_OK].SetSeOk(SE_SYS_DECIDE_L);
    m_Buttons[BUTTON_OK].SetShown(false);
    m_Buttons[BUTTON_BACK].SetInput(BsMenuMgr::INPUT_B);
    m_Buttons[BUTTON_BACK].SetShown(true);
    m_Ok.Set(MESSAGE_FILE, LABEL_OK);
    SetPageBackLabel();
    m_Answer = entry::Call(m_TalkNext);
    if (m_Answer.kind != Message::KIND_CLOSE) {
        ShowInfo();
    }
    CloseMessage();
}

} // namespace menu
} // namespace leaf
