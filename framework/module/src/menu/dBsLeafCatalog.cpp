#include "menu/dBsLeafCatalog.h"

#include "Bs/dBsMenuMgr.h"
#include "dDiagnose.h"
#include "dRomFile.h"
#include "game/dLayoutFile.h"
#include "leaf/dPlugin.h"
#include "menu/dLeafMenuEntry.h"
#include "menu/dLeafMenuInput.h"
#include "menu/dLeafMenuLabel.h"
#include "menu/dLeafMenuPane.h"
#include "nw/lyt/lyt_Pane.h"
#include "nw/lyt/lyt_TextBox.h"
#include "Other/dPaneVisible.h"
#include "Other/dTouchState.h"
#include "sead/seadFixedSafeString.h"
#include "sead/seadHeap.h"
#include "sead/seadHeapMgr.h"
#include "settings/dSettings.h"
#include "Sound/dSoundLabel.h"
#include "Sound/dSoundMgr.h"
#include "ssys/ma/dAllocator.h"
#include "ssys/ma/lyt/lyt_Api.h"
#include "ssys/ma/lyt/dLayoutMgr.h"

namespace leaf {
namespace menu {
namespace {
const char* const LAYOUT_ARCHIVE = LEAF_ROM_FILE("Layout/leaf/leaf_catalog.arc");
const char* const LAYOUT_NAME = "leaf_catalog.bclyt";

// the cells in the layout
const f32 CELL_SPACE = 40.0f;
const f32 CELL_LEFT = -125.0f;
const f32 CELL_TOP = 24.0f;
const f32 SCROLL_HALF_LENGTH = 44.0f;
// the bubble with the name: above its cell, and it stays on the board
const f32 NAME_Y = 26.0f;
const f32 NAME_BORDER = 22.0f;
const f32 NAME_WIDTH_MIN = 48.0f;
const f32 NAME_EDGE = 152.0f;
const f32 NAME_TAIL_BORDER = 14.0f; // (the tail stays between the round ends)

typedef sead::FixedSafeString<17> PaneName;

// what the player has typed
char16 s_SearchText[TEXT_SIZE_MAX];

f32 Clamp(f32 value, f32 limit)
{
    return value < -limit ? -limit : value > limit ? limit : value;
}
} // namespace

BsLeafCatalog* BsLeafCatalog::s_pInstance = NULL;
BsLeafCatalog::Place BsLeafCatalog::s_Place;
BsLeafCatalog::Result BsLeafCatalog::s_Result;
u16 BsLeafCatalog::s_SelectedItem = CATALOG_GAP;
bool BsLeafCatalog::s_IsPicking = false;
void (*BsLeafCatalog::s_CloseFunction)() = NULL;

BsLeafCatalog::BsLeafCatalog()
    : BsLeafBoard(m_Buttons, BUTTON_NUM), m_Scroll(ROW_NUM), m_Pictures(m_PicturePlaces, PICTURE_NUM), m_State(STATE_WAIT),
      m_ShownScroll(0), m_Answer(NULL), m_HitNum(0)
{
    s_pInstance = this;
    s_Result = RESULT_CLOSE;
    s_SelectedItem = CATALOG_GAP;
}

BsLeafCatalog::~BsLeafCatalog()
{
    s_pInstance = NULL;
}

void BsLeafCatalog::SetEntry(const Entry& entry)
{
    if (s_Place.entry == &entry) {
        return;
    }
    s_Place.entry = &entry;
    s_Place.page = entry.catalog->hasFavorites ? 1 : 0; // (the favorites are empty at first)
    s_Place.scroll = 0;
    s_Place.selected = INDEX_NONE;
    s_Place.isSearch = false;
    s_SearchText[0] = 0;
}

void (*BsLeafCatalog::TakeCloseFunction())()
{
    void (*function)() = s_CloseFunction;
    s_CloseFunction = NULL;
    return function;
}

const Entry& BsLeafCatalog::GetSearchEntry()
{
    static constexpr Entry ENTRY =
        Text(LABEL_SEARCH, s_SearchText).Keyboard(LABEL_SEARCH, ICON_QUESTION_YELLOW).OnChange(StartSearch);
    return ENTRY;
}

void BsLeafCatalog::StartSearch()
{
    s_Place.isSearch = true;
    s_Place.scroll = 0;
    s_Place.selected = INDEX_NONE;
}

oml::framework::Result BsLeafCatalog::Initialize()
{
    // (the heap of the menus, as BsMenuMgr::UpdateRequest)
    sead::ScopedCurrentHeapSetter setter(ssys::ma::lyt::GetAllocator()->m_pHeap);
    const game::LayoutFile::State state = ReadBoard(LAYOUT_ARCHIVE);
    const game::LayoutFile::State pictureState = m_Pictures.Read(*s_Place.entry);
    if (state == game::LayoutFile::STATE_LOADING || pictureState == game::LayoutFile::STATE_LOADING) {
        return oml::framework::RESULT_RETRY;
    }
    if (state == game::LayoutFile::STATE_ERROR || pictureState == game::LayoutFile::STATE_ERROR || !BuildBoard(LAYOUT_NAME)) {
        // (the window ends at once)
        Diagnose(DIAGNOSE_LAYOUT);
        m_State = STATE_END;
        return oml::framework::RESULT_SUCCESS;
    }
    if (!m_File.FreeTextureArchives()) {
        return oml::framework::RESULT_RETRY;
    }
    m_Favorites.Open(*s_Place.entry);
    SetupBoard();
    m_Scroll.Setup(m_Layout.FindPane("N_scroll"), CELL_SPACE, SCROLL_HALF_LENGTH);
    SetupPanes();
    SetupButtons();
    SetBackLabel(LABEL_BACK, true);
    if (s_Place.isSearch) {
        Search();
    }
    ShowPage();
    return oml::framework::RESULT_SUCCESS;
}

oml::framework::Result BsLeafCatalog::Finalize()
{
    // (the game can end the window too)
    RestoreBackground();
    m_Scroll.Finalize();
    m_Favorites.Save();
    return oml::framework::RESULT_SUCCESS;
}

oml::framework::Result BsLeafCatalog::Calc()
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
        break;
    case STATE_MESSAGE:
        if (m_Dialog.Update()) {
            m_Answer = entry::Call(m_Dialog.TakeNext());
            CloseMessage();
        }
        break;
    case STATE_OUT:
        if (MoveOut()) {
            m_State = STATE_END;
        }
        break;
    case STATE_END:
        StopSelf();
        return oml::framework::RESULT_SUCCESS;
    }
    if (m_State != STATE_WAIT && m_State != STATE_END) {
        if (m_Pictures.Update()) {
            m_Layout.m_IsAnimationChanged = 1;
        }
    }
    if (m_Layout.m_IsAnimationChanged) {
        m_Layout.Animate();
    }
    return oml::framework::RESULT_SUCCESS;
}

oml::framework::Result BsLeafCatalog::Draw()
{
    if (m_State != STATE_WAIT && m_State != STATE_END) {
        ssys::ma::lyt::LayoutMgr::Get()->Register(&m_Layout, true);
    }
    return oml::framework::RESULT_SUCCESS;
}

void BsLeafCatalog::SetupPanes()
{
    PaneName name, small;
    for (s32 i = 0; i < CELL_NUM; i++) {
        name.format("N_cell_%02d", i);
        m_Layout.FindPane(name.getCString())->SetTranslate(GetCellPosition(i));
        name.format("P_edges_%02d", i);
        m_pSelectedEdges[i] = m_Layout.FindPane(name.getCString());
        name.format("P_bgs_%02d", i);
        m_pSelectedCells[i] = m_Layout.FindPane(name.getCString());
        name.format("P_pic_%02d", i);
        small.format("P_add_%02d", i);
        m_Pictures.SetPlace(i, m_Layout.FindPane(name.getCString()), m_Layout.FindPane(small.getCString()));
    }
    for (s32 i = 0; i < PAGE_MAX; i++) {
        name.format("P_tabpic_%02d", i);
        small.format("P_tabadd_%02d", i);
        m_Pictures.SetPlace(PICTURE_PAGE + i, m_Layout.FindPane(name.getCString()), m_Layout.FindPane(small.getCString()));
        const s32 group = i - GetFirstGroupPage();
        if (group >= 0 && group < GetCatalog().groupNum) {
            m_Pictures.Show(PICTURE_PAGE + i, GetCatalog().getPicture(GetCatalog().groups[group].picture));
        }
    }
    static const char* const BUTTON_STARS[STAR_NUM] = {"T_tabstar", "T_star_off", "T_star_on"};
    for (s32 i = 0; i < STAR_NUM; i++) {
        m_ButtonStars[i].Setup(m_Layout.FindTextBox(BUTTON_STARS[i]));
        m_ButtonStars[i].SetSymbol(SYMBOL_STAR);
    }
    for (s32 i = 0; i < CELL_NUM; i++) {
        name.format("T_star_%02d", i);
        m_Stars[i].Setup(m_Layout.FindTextBox(name.getCString()));
        m_Stars[i].SetSymbol(SYMBOL_STAR);
    }
    SetVisible("T_tabstar", HasFavorites());
    m_Name.Setup(m_Layout.FindTextBox("T_name"));
    m_Empty.Setup(m_Layout.FindTextBox("T_empty"));
}

nn::math::VEC3 BsLeafCatalog::GetCellPosition(s32 cell)
{
    return nn::math::VEC3(CELL_LEFT + cell % COLUMN_NUM * CELL_SPACE, CELL_TOP - cell / COLUMN_NUM * CELL_SPACE, 0.0f);
}

void BsLeafCatalog::SetupButtons()
{
    BeginButtons();
    PaneName hit, root;
    for (s32 i = 0; i < CELL_NUM; i++) {
        hit.format("B_cell_%02d", i);
        root.format("N_cell_%02d", i);
        LeafMenuButton& button = m_Buttons[BUTTON_CELL + i];
        button.Setup(&m_Layout, hit.getCString(), root.getCString(), NULL, BUTTON_CELL + i, 0, SE_SYS_DECIDE);
        // (so one can be pressed right after the other)
        button.SetImmediate(true);
    }
    for (s32 i = 0; i < PAGE_MAX; i++) {
        hit.format("B_tab_%02d", i);
        root.format("N_tab_%02d", i);
        LeafMenuButton& button = m_Buttons[BUTTON_PAGE + i];
        button.Setup(&m_Layout, hit.getCString(), root.getCString(), NULL, BUTTON_PAGE + i, 0, SE_SYS_DECIDE);
        button.SetImmediate(true);
        button.SetShown(i < GetPageNum());
    }
    m_Buttons[BUTTON_SEARCH].Setup(&m_Layout, "B_search", "N_search", "P_search_sel", BUTTON_SEARCH, BsMenuMgr::INPUT_X,
                                   SE_SYS_DECIDE);
    m_Buttons[BUTTON_STAR].Setup(&m_Layout, "B_star", "N_star", "P_star_sel", BUTTON_STAR, BsMenuMgr::INPUT_Y, SE_SYS_DECIDE);
    m_Buttons[BUTTON_STAR].SetShown(HasFavorites());
    m_Buttons[BUTTON_BUILD].Setup(&m_Layout, "B_build", "N_build", "P_build_sel", BUTTON_BUILD, 0, SE_SYS_DECIDE);
    m_Buttons[BUTTON_BUILD].SetShown(GetCatalog().builder != NULL);
    m_Buttons[BUTTON_BACK].Setup(&m_Layout, "B_back", "N_back", "P_back_sel", BUTTON_BACK, BsMenuMgr::INPUT_B, SE_SYS_CANCEL);
    EndButtons();
    m_Control.m_Flags2 = ButtonActionControl::ENABLE_TOUCH | ButtonActionControl::ENABLE_NODE_SHORTCUT |
                         ButtonActionControl::ENABLE_CURSOR_PERMANENT;
    m_Control.SetFlags(ButtonActionControl::FLAG_100);
    m_Control.InitializeCursor(true);
    // (MoveCursor has the cursor keys)
    m_Cursor.BeginSideways();
}

void BsLeafCatalog::ShowPage()
{
    if (s_Place.isSearch) {
        SetPlate(MESSAGE_FILE, LABEL_RESULTS);
    } else if (IsFavorites()) {
        SetPlate(MESSAGE_FILE, LABEL_FAVORITES);
    } else {
        SetPlate(GetPlugin().messageFile, GetGroup().label);
    }
    m_Empty.Set(MESSAGE_FILE, IsFavorites() ? LABEL_NO_FAVORITES : LABEL_NOTHING_FOUND);
    SetVisible("T_empty", GetItemNum() == 0);
    SetVisible("N_scroll", IsScrolling());
    m_Scroll.SetEntryNum(GetRowNum(), s_Place.scroll);
    ShowTabs();
    ShowCells();
}

void BsLeafCatalog::ShowTabs()
{
    PaneName name;
    for (s32 i = 0; i < GetPageNum(); i++) {
        const bool isOpen = !s_Place.isSearch && i == s_Place.page;
        name.format("P_tabedges_%02d", i);
        SetVisible(name.getCString(), isOpen);
        name.format("P_tabbgs_%02d", i);
        SetVisible(name.getCString(), isOpen);
    }
}

void BsLeafCatalog::ShowCells()
{
    m_ShownScroll = m_Scroll.GetScroll();
    for (s32 i = 0; i < CELL_NUM; i++) {
        const s32 index = GetIndex(i);
        m_Buttons[BUTTON_CELL + i].SetShown(index != INDEX_NONE);
        if (index != INDEX_NONE) {
            m_Pictures.Show(i, GetCatalog().getPicture(GetItem(index)));
        } else {
            m_Pictures.Hide(i);
        }
        // (among the favorites all have one)
        const bool hasStar = index != INDEX_NONE && !IsFavorites() && m_Favorites.Contains(GetItem(index));
        SetFlagVisible(m_Stars[i].m_pTextBox, hasStar);
    }
    ShowSelection();
}

void BsLeafCatalog::OpenPage(s32 page)
{
    const bool hasCursor = m_Cursor.IsShown();
    s_Place.isSearch = false;
    s_Place.page = page;
    s_Place.scroll = 0;
    s_Place.selected = hasCursor && GetItemNum() > 0 ? 0 : INDEX_NONE;
    ShowPage();
    if (s_Place.selected != INDEX_NONE) {
        m_Cursor.Focus(BUTTON_CELL);
    }
}

void BsLeafCatalog::Search()
{
    char16 part[NAME_LENGTH];
    search::Fold(part, s_SearchText);
    m_HitNum = 0;
    for (s32 i = 0; i < GetCatalog().groupNum; i++) {
        const CatalogGroup& group = GetCatalog().groups[i];
        Name name;
        char16 text[NAME_LENGTH];
        ReadText(&name, GetPlugin().messageFile, group.label);
        search::Fold(text, name.GetWord());
        const bool isGroupHit = search::Contains(text, part);
        for (s32 j = 0; j < group.itemNum && m_HitNum < HIT_MAX; j++) {
            if (group.items[j] == CATALOG_GAP) {
                continue;
            }
            if (!isGroupHit) {
                entry::ReadCatalogName(&name, GetCatalog(), group.items[j]);
                search::Fold(text, name.GetWord());
            }
            if (isGroupHit || search::Contains(text, part)) {
                m_Hits[m_HitNum++] = group.items[j];
            }
        }
    }
}

s32 BsLeafCatalog::GetIndex(s32 cell) const
{
    const s32 index = m_Scroll.GetScroll() * COLUMN_NUM + cell;
    const bool isThing = cell >= 0 && cell < CELL_NUM && index < GetItemNum() && GetItem(index) != CATALOG_GAP;
    return isThing ? index : INDEX_NONE;
}

s32 BsLeafCatalog::GetSelectedCell() const
{
    const s32 cell = s_Place.selected - m_Scroll.GetScroll() * COLUMN_NUM;
    return s_Place.selected != INDEX_NONE && cell >= 0 && cell < CELL_NUM ? cell : INDEX_NONE;
}

void BsLeafCatalog::Select(s32 index)
{
    if (index != s_Place.selected) {
        s_Place.selected = index;
        ShowSelection();
    }
}

void BsLeafCatalog::ShowSelection()
{
    const s32 selected = GetSelectedCell();
    for (s32 i = 0; i < CELL_NUM; i++) {
        SetFlagVisible(m_pSelectedEdges[i], i == selected);
        SetFlagVisible(m_pSelectedCells[i], i == selected);
    }
    SetVisible("N_name", selected != INDEX_NONE);
    const bool hasStar = selected != INDEX_NONE && m_Favorites.Contains(GetItem(s_Place.selected));
    SetVisible("T_star_on", hasStar);
    SetVisible("T_star_off", !hasStar);
    m_Layout.m_IsAnimationChanged = 1;
    if (selected == INDEX_NONE) {
        return;
    }
    Name name;
    entry::ReadCatalogName(&name, GetCatalog(), GetItem(s_Place.selected));
    m_Name.SetLongWord(&name);
    f32 width = m_Name.GetWidth() + NAME_BORDER;
    if (width < NAME_WIDTH_MIN) {
        width = NAME_WIDTH_MIN;
    }
    const nn::math::VEC3 cell = GetCellPosition(selected);
    const f32 x = Clamp(cell.x, NAME_EDGE - width * 0.5f);
    pane::SetPillWidth(m_Layout, "N_namebg", width);
    m_Layout.FindPane("N_name")->SetTranslate(nn::math::VEC3(x, cell.y + NAME_Y, 0.0f));
    nw::lyt::Pane* tail = m_Layout.FindPane("P_name_tail");
    const f32 tailX = Clamp(cell.x - x, width * 0.5f - NAME_TAIL_BORDER);
    tail->SetTranslate(nn::math::VEC3(tailX, tail->m_Translate.y, 0.0f));
}

void BsLeafCatalog::UpdateSelect()
{
    const bool isFree = !m_Control.IsSelectOkOngoing();
    if (isFree && OpenAnswer()) {
        return;
    }
    // the button that opens the menu closes everything
    if (isFree && IsOpenTrig()) {
        SoundMgr::PlaySound(SE_SYS_CANCEL, 0.0f);
        Close(RESULT_CLOSE);
        return;
    }
    if (isFree && MoveCursor()) {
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
    if (m_Control.IsCurrentPressed()) {
        const s32 index = GetIndex(m_Control.GetCurrent()->GetIndex() - BUTTON_CELL);
        if (index != INDEX_NONE) {
            Select(index);
        }
    }
    UpdateScroll();
    UpdatePageKeys();
}

void BsLeafCatalog::UpdateScroll()
{
    if (!IsScrolling()) {
        return;
    }
    if (m_Scroll.Update()) {
        m_Layout.m_IsAnimationChanged = 1;
    }
    if (m_Scroll.GetScroll() != m_ShownScroll) {
        // (by touch: the selected cell can move away)
        if (GetSelectedCell() == INDEX_NONE) {
            s_Place.selected = INDEX_NONE;
        }
        ShowCells();
    }
}

void BsLeafCatalog::UpdatePageKeys()
{
    BsMenuMgr* mgr = BsMenuMgr::s_pInstance;
    const s32 last = GetPageNum() - 1;
    s32 page = s_Place.page;
    if (mgr->IsPressed(BsMenuMgr::INPUT_L)) {
        page = page > 0 ? page - 1 : last;
    } else if (mgr->IsPressed(BsMenuMgr::INPUT_R)) {
        page = page < last ? page + 1 : 0;
    } else {
        return;
    }
    SoundMgr::PlaySound(SE_SYS_DECIDE, 0.0f);
    OpenPage(page);
}

bool BsLeafCatalog::MoveCursor()
{
    BsMenuMgr* mgr = BsMenuMgr::s_pInstance;
    if (g_TouchState.isTouch || g_TouchState.prevIsTouch || GetItemNum() == 0) {
        return false;
    }
    const bool isLeft = mgr->IsTrigOrRepeat(BsMenuMgr::INPUT_DPAD_LEFT | BsMenuMgr::INPUT_CPAD_LEFT);
    const bool isRight = mgr->IsTrigOrRepeat(BsMenuMgr::INPUT_DPAD_RIGHT | BsMenuMgr::INPUT_CPAD_RIGHT);
    const bool isUp = mgr->IsTrigOrRepeat(BsMenuMgr::INPUT_DPAD_UP | BsMenuMgr::INPUT_CPAD_UP);
    const bool isDown = mgr->IsTrigOrRepeat(BsMenuMgr::INPUT_DPAD_DOWN | BsMenuMgr::INPUT_CPAD_DOWN);
    const bool isMoving = isLeft || isRight || isUp || isDown;
    if (!isMoving && !mgr->IsPressed(BsMenuMgr::INPUT_A)) {
        return false;
    }
    const s32 cell = GetSelectedCell();
    if (cell == INDEX_NONE) {
        // (A must not press what the player has not seen yet)
        FocusIndex(m_Scroll.GetScroll() * COLUMN_NUM);
        return true;
    }
    if (!isMoving) {
        // (after a touch A goes on with the same thing)
        if (!m_Cursor.IsShown()) {
            m_Cursor.Focus(BUTTON_CELL + cell);
        }
        return false;
    }
    const s32 index = s_Place.selected;
    const s32 last = GetItemNum() - 1;
    const s32 column = index % COLUMN_NUM;
    if (isLeft && column > 0) {
        FocusIndex(index - 1);
    } else if (isRight && column < COLUMN_NUM - 1 && index < last && GetItem(index + 1) != CATALOG_GAP) {
        FocusIndex(index + 1);
    } else if (isUp && index >= COLUMN_NUM) {
        FocusIndex(index - COLUMN_NUM);
    } else if (isDown && index / COLUMN_NUM < last / COLUMN_NUM) {
        FocusIndex(index + COLUMN_NUM < last ? index + COLUMN_NUM : last);
    }
    return true;
}

void BsLeafCatalog::FocusIndex(s32 index)
{
    // (a row can end before the others)
    while (GetItem(index) == CATALOG_GAP) {
        index--;
    }
    const s32 row = index / COLUMN_NUM;
    const s32 scroll = m_Scroll.GetScroll();
    s_Place.selected = index;
    bool isScrolled = false;
    if (row < scroll) {
        isScrolled = m_Scroll.Move(-1);
    } else if (row >= scroll + ROW_NUM) {
        isScrolled = m_Scroll.Move(1);
    }
    if (isScrolled) {
        ShowCells();
    } else {
        ShowSelection();
    }
    const s32 cell = GetSelectedCell();
    m_Cursor.Focus(BUTTON_CELL + cell);
    if (!isScrolled) {
        m_Buttons[BUTTON_CELL + cell].PlaySound();
    }
}

void BsLeafCatalog::Decide(s32 button)
{
    m_Layout.m_IsAnimationChanged = 1;
    if (button == BUTTON_BACK) {
        GoBack();
    } else if (button == BUTTON_SEARCH) {
        Close(RESULT_SEARCH);
    } else if (button == BUTTON_STAR) {
        ToggleFavorite();
    } else if (button == BUTTON_BUILD) {
        OpenBuilder();
    } else if (button >= BUTTON_PAGE && button < BUTTON_PAGE + PAGE_MAX) {
        OpenPage(button - BUTTON_PAGE);
    } else if (button >= BUTTON_CELL && button < BUTTON_CELL + CELL_NUM) {
        PressItem(button - BUTTON_CELL);
    }
}

void BsLeafCatalog::PressItem(s32 cell)
{
    const s32 index = GetIndex(cell);
    if (index == INDEX_NONE) {
        return;
    }
    Select(index);
    if (s_IsPicking) {
        Close(RESULT_BUILD);
        return;
    }
    m_Answer = GetCatalog().press(GetItem(index));
    m_Cursor.SetFirst(BUTTON_CELL + cell);
}

void BsLeafCatalog::ToggleFavorite()
{
    if (s_Place.selected == INDEX_NONE) {
        OpenBubble(MESSAGE_FILE, Info(LABEL_FAVORITES_SELECT));
        return;
    }
    if (!m_Favorites.Toggle(GetItem(s_Place.selected))) {
        OpenBubble(MESSAGE_FILE, Info(LABEL_FAVORITES_FULL));
        return;
    }
    if (!IsFavorites()) {
        ShowCells();
        return;
    }
    // (it is gone from this page, the next one takes its place)
    const bool hasCursor = m_Cursor.IsShown();
    const s32 last = GetItemNum() - 1;
    s_Place.selected = s_Place.selected < last ? s_Place.selected : last;
    const s32 lastScroll = GetRowNum() > ROW_NUM ? GetRowNum() - ROW_NUM : 0;
    s_Place.scroll = m_Scroll.GetScroll() < lastScroll ? m_Scroll.GetScroll() : lastScroll;
    ShowPage();
    if (hasCursor && s_Place.selected != INDEX_NONE) {
        m_Cursor.SetFirst(BUTTON_CELL + GetSelectedCell());
    }
}

void BsLeafCatalog::OpenBuilder()
{
    m_Answer = GetCatalog().builder->check();
    if (m_Answer.IsNone()) {
        Close(RESULT_BUILD);
    }
}

bool BsLeafCatalog::OpenAnswer()
{
    if (settings::TakeError()) {
        OpenBubble(MESSAGE_FILE, Error(LABEL_NOT_SAVED));
        return true;
    }
    if (m_Answer.IsNone()) {
        return false;
    }
    const Message answer = m_Answer;
    m_Answer = NULL;
    switch (answer.kind) {
    case Message::KIND_CLOSE:
        s_CloseFunction = answer.function;
        Close(RESULT_CLOSE);
        break;
    case Message::KIND_PICK:
    case Message::KIND_TALK:
        // (only the menu can show them)
        return false;
    default:
        OpenBubble(GetPlugin().messageFile, answer);
        break;
    }
    return true;
}

void BsLeafCatalog::OpenBubble(const char* file, const Message& message)
{
    m_Control.UnselectActive();
    m_Dialog.Open(file, message, true);
    m_State = STATE_MESSAGE;
}

void BsLeafCatalog::CloseMessage()
{
    for (s32 i = 0; i < GetPageNum(); i++) {
        m_Buttons[BUTTON_PAGE + i].SetEnabled(true);
    }
    m_Buttons[BUTTON_STAR].SetEnabled(HasFavorites());
    m_Buttons[BUTTON_BUILD].SetEnabled(GetCatalog().builder != NULL);
    m_Buttons[BUTTON_SEARCH].SetEnabled(true);
    m_Buttons[BUTTON_BACK].SetEnabled(true);
    // (and the buttons of the cells)
    ShowCells();
    m_Cursor.SetEnabled(true);
    if (GetSelectedCell() != INDEX_NONE) {
        m_Cursor.SetFirst(BUTTON_CELL + GetSelectedCell());
    }
    m_State = STATE_SELECT;
}

void BsLeafCatalog::GoBack()
{
    if (s_Place.isSearch) {
        OpenPage(s_Place.page);
    } else {
        Close(RESULT_BACK);
    }
}

void BsLeafCatalog::Close(Result result)
{
    s_Result = result;
    s_SelectedItem = s_Place.selected != INDEX_NONE ? GetItem(s_Place.selected) : CATALOG_GAP;
    s_Place.scroll = m_Scroll.GetScroll();
    m_Cursor.SetEnabled(false);
    if (result == RESULT_CLOSE) {
        RestoreBackground();
    }
    m_State = STATE_OUT;
}
} // namespace menu
} // namespace leaf
