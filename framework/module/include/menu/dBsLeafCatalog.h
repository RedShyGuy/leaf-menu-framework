#pragma once

#include "types.h"
#include "leaf/dCatalog.h"
#include "menu/dBsLeafBoard.h"
#include "menu/dLeafMenuButton.h"
#include "menu/dLeafMenuFavorites.h"
#include "menu/dLeafMenuPictures.h"
#include "menu/dLeafMenuScroll.h"
#include "menu/dLeafMenuSearch.h"
#include "menu/dLeafMenuText.h"
#include "nn/math/math_Vector3.h"
#include "script/dWordFix.h"

namespace leaf {
namespace menu {
// The window of a catalog (leaf/dCatalog.h): buttons for the groups, a page of pictures that scrolls, and a search.
//
// - One thing is selected (yellow), and a bubble above it has its name. A press uses it; holding the finger on it shows only
//   the name first.
// - With Catalog::Favorites the first page has the things the player has marked with a star.
// - For the builder a press only picks the thing and goes back there.
// - LeafMenuPictures puts the pictures into the cells and the buttons of the groups.
// - The keyboard needs the memory of the window, so the window ends for the search: BsLeafMenuMgr opens the keyboard with
//   GetSearchEntry and then a new window, which starts where the last one was.
class BsLeafCatalog : public BsLeafBoard
{
public:
    // why the window has ended
    enum Result
    {
        RESULT_CLOSE, // everything closes (also when the game has ended it)
        RESULT_BACK,  // back to the menu
        RESULT_SEARCH,
        RESULT_BUILD, // the builder of the catalog opens (also after a pick)
    };

    BsLeafCatalog();
    virtual ~BsLeafCatalog();

    virtual oml::framework::Result Initialize();
    virtual oml::framework::Result Finalize();
    virtual oml::framework::Result Calc();
    virtual oml::framework::Result Draw();

    // the entry of the catalog the next windows are for
    static void SetEntry(const Entry& entry);
    // the next windows are for picking a thing for the builder
    static void SetPicking(bool isPicking) { s_IsPicking = isPicking; }
    static bool IsPicking() { return s_IsPicking; }
    static Result GetResult() { return s_Result; }
    // the selected thing (CATALOG_GAP: none)
    static u16 GetSelectedItem() { return s_SelectedItem; }
    // the function the window was closed for (leaf::Close, NULL: none), only once
    static void (*TakeCloseFunction())();
    // the text of the search, for the keyboard
    static const Entry& GetSearchEntry();

    static BsLeafCatalog* s_pInstance; // the open window (NULL: none)

private:
    enum State
    {
        STATE_WAIT, // the map goes away
        STATE_IN,
        STATE_SELECT,
        STATE_MESSAGE,
        STATE_OUT,
        STATE_END,
    };
    // (assets/Layout/leaf_catalog.json)
    static const s32 ROW_NUM = 3;
    static const s32 COLUMN_NUM = 7;
    static const s32 CELL_NUM = ROW_NUM * COLUMN_NUM;
    // the pages: the favorites and the groups
    static const s32 PAGE_MAX = CATALOG_GROUP_MAX + 1;
    static const s32 PAGE_FAVORITES = 0;
    enum ButtonIndex
    {
        BUTTON_CELL = 0,
        BUTTON_PAGE = BUTTON_CELL + CELL_NUM,
        BUTTON_SEARCH = BUTTON_PAGE + PAGE_MAX,
        BUTTON_STAR,
        BUTTON_BUILD,
        BUTTON_BACK,
        BUTTON_DIALOG,
        BUTTON_NUM = BUTTON_DIALOG + LeafMenuDialog::BUTTON_NUM,
    };
    // the places of the pictures: the cells first, they are drawn first
    static const s32 PICTURE_PAGE = CELL_NUM;
    static const s32 PICTURE_NUM = CELL_NUM + PAGE_MAX;
    static const s32 INDEX_NONE = -1;
    // the things a search finds at most
    static const s32 HIT_MAX = 512;
    static const u32 NAME_LENGTH = search::LENGTH + 1;
    static const u32 NAME_SHOWN = 32;
    typedef script::WordFix<NAME_LENGTH> Name;

    static const s32 STAR_NUM = 3; // (of the buttons)

    // what the window shows; the next one goes on there
    struct Place
    {
        const Entry* entry;
        s32 page;
        s32 scroll;
        s32 selected; // (INDEX_NONE: nothing)
        bool isSearch; // the things with s_SearchText
    };

    const Catalog& GetCatalog() const { return *s_Place.entry->catalog; }
    bool HasFavorites() const { return GetCatalog().hasFavorites; }
    // the pages in front of the groups
    s32 GetFirstGroupPage() const { return HasFavorites() ? 1 : 0; }
    s32 GetPageNum() const { return GetFirstGroupPage() + GetCatalog().groupNum; }
    bool IsFavorites() const { return !s_Place.isSearch && HasFavorites() && s_Place.page == PAGE_FAVORITES; }
    const CatalogGroup& GetGroup() const { return GetCatalog().groups[s_Place.page - GetFirstGroupPage()]; }

    void SetupButtons();
    void SetupPanes();
    // the page of s_Place
    void ShowPage();
    void ShowTabs();
    // the pictures at the place of the scroll bar
    void ShowCells();
    void OpenPage(s32 page);
    // the things of all groups whose name, or the name of their group, has the text
    void Search();
    // the keyboard has a new text
    static void StartSearch();

    void Select(s32 index);
    // the yellow cell and the bubble with its name
    void ShowSelection();

    void UpdateSelect();
    void UpdateScroll();
    // The cursor keys go in all four directions and scroll at the first and the last row.
    // (true: a key was used)
    bool MoveCursor();
    // the cursor on a thing, which is shown or a row beside those that are
    void FocusIndex(s32 index);
    // L and R
    void UpdatePageKeys();
    void Decide(s32 button);
    void PressItem(s32 cell);
    // the star of the selected thing
    void ToggleFavorite();
    void OpenBuilder();
    // goes on with what waits: that something was not saved, or what a press has returned; false: nothing
    bool OpenAnswer();
    void OpenBubble(const char* file, const Message& message);
    void CloseMessage();
    void GoBack();
    void Close(Result result);

    s32 GetItemNum() const { return s_Place.isSearch ? m_HitNum : IsFavorites() ? m_Favorites.GetNum() : GetGroup().itemNum; }
    u16 GetItem(s32 index) const
    {
        return s_Place.isSearch ? m_Hits[index] : IsFavorites() ? m_Favorites.Get(index) : GetGroup().items[index];
    }
    s32 GetRowNum() const { return (GetItemNum() + COLUMN_NUM - 1) / COLUMN_NUM; }
    bool IsScrolling() const { return GetRowNum() > ROW_NUM; }
    // the index of the thing in a cell (INDEX_NONE: empty)
    s32 GetIndex(s32 cell) const;
    // the cell of the selected thing (INDEX_NONE: none, or it is not shown)
    s32 GetSelectedCell() const;
    static nn::math::VEC3 GetCellPosition(s32 cell);

    LeafMenuScroll m_Scroll;
    LeafMenuPictures::Place m_PicturePlaces[PICTURE_NUM];
    LeafMenuPictures m_Pictures;
    LeafMenuButton m_Buttons[BUTTON_NUM];
    LeafMenuFavorites m_Favorites;
    LeafMenuSized<LeafMenuLabel, 1> m_Stars[CELL_NUM];
    LeafMenuSized<LeafMenuLabel, 1> m_ButtonStars[STAR_NUM];
    // (what is yellow)
    nw::lyt::Pane* m_pSelectedEdges[CELL_NUM];
    nw::lyt::Pane* m_pSelectedCells[CELL_NUM];
    LeafMenuSized<LeafMenuLabel, NAME_SHOWN> m_Name;
    LeafMenuSized<LeafMenuLabel, 30> m_Empty;
    State m_State;
    s32 m_ShownScroll;
    Message m_Answer; // what a press has returned, until it is shown
    u16 m_Hits[HIT_MAX];
    s32 m_HitNum;

    static Place s_Place;
    static Result s_Result;
    static u16 s_SelectedItem;
    static bool s_IsPicking;
    static void (*s_CloseFunction)();
};
} // namespace menu
} // namespace leaf
