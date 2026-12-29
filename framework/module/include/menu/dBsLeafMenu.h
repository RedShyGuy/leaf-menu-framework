#pragma once

#include "types.h"
#include "leaf/dPlugin.h"
#include "menu/dBsLeafBoard.h"
#include "menu/dLeafMenuButton.h"
#include "menu/dLeafMenuDrawings.h"
#include "menu/dLeafMenuInfo.h"
#include "menu/dLeafMenuNumber.h"
#include "menu/dLeafMenuRow.h"
#include "menu/dLeafMenuScroll.h"
#include "menu/dLeafMenuTalk.h"
#include "menu/dLeafMenuText.h"
#include "menu/dLeafMenuTicker.h"

namespace leaf {
namespace menu {
// The menu: a board on the lower screen with the entries of the plugin (leaf/dEntry.h). A page is a folder with a line per
// entry, or a choice with a line per value; it scrolls when it has more lines than fit.
//
// - LeafMenuRow draws a line, LeafMenuButton is what is touched, LeafMenuScroll the scroll bar.
// - One line is selected (yellow), by touch or with the cursor keys, and LeafMenuInfo tells on the upper screen what it
//   does; the info button (or X) turns these texts off. A touch of a name only selects, a touch of the value uses it.
// - LeafMenuDialog is the bubble for what the player has to read or to decide, LeafMenuTalk the talk window of the game on
//   the upper screen. What a button returns (struct Message) is shown one after the other by OpenAnswer.
// - LeafMenuNumber is the number pad. The keyboard needs the memory of the menu, so the menu ends for it, and for a catalog
//   too: BsLeafMenuMgr opens the other window and then a new menu, which starts where the last one was.
class BsLeafMenu : public BsLeafBoard
{
public:
    BsLeafMenu();
    virtual ~BsLeafMenu();

    virtual oml::framework::Result Initialize();
    virtual oml::framework::Result Finalize();
    virtual oml::framework::Result Calc();
    virtual oml::framework::Result Draw();

    // the entry whose keyboard or catalog the menu has ended for (NULL: none), only once
    static const Entry* TakeNextEntry();
    // what the menu was closed for (leaf::Close, leaf::OpenGameMenu; Message::IsNone: nothing), only once
    static Message TakeClosing();

    static BsLeafMenu* s_pInstance; // the open menu (NULL: none)

private:
    enum State
    {
        STATE_WAIT,   // the map goes away
        STATE_IN,     // the board comes from below
        STATE_SELECT, // the lines of a page
        STATE_LEAVE,  // the board goes down to change between the lines and the number pad
        STATE_COME,   // and comes up again
        STATE_NUMBER, // the number pad
        STATE_MESSAGE, // the bubble: a message or a question
        STATE_TALK,   // somebody talks on the upper screen
        STATE_HIDE,   // the board goes away for the keyboard or a catalog
        STATE_OUT,    // the board goes away
        STATE_END,
    };
    // (assets/Layout/leaf_menu.json)
    static const s32 ROW_NUM = 4;
    enum ButtonIndex
    {
        BUTTON_ROW = 0,
        BUTTON_INFO = BUTTON_ROW + ROW_NUM,
        BUTTON_SHIELD, // (only on the first page)
        BUTTON_OK, // (with the number pad and in a talk: the next page)
        BUTTON_BACK, // (in a talk: skip)
        BUTTON_DIALOG,
        BUTTON_NUM = BUTTON_DIALOG + LeafMenuDialog::BUTTON_NUM,
    };
    // (the values of a choice can be a page above the deepest folder, and one of a message above that)
    static const s32 LEVEL_MAX = FOLDER_DEPTH_MAX + 2;
    static const s32 INDEX_NONE = -1;
    // what is on the board
    enum Mode
    {
        MODE_LINES,
        MODE_NUMBER,
    };
    // a page that is open; the ones below it come back with the back button
    struct Level
    {
        const Entry* page; // a folder or a choice
        s32 scroll;
        s32 row; // the line that opened the next page
        bool isPick; // opened by a message (leaf::Pick)
    };
    // the pages that were open when the menu ended: the next one starts there
    struct Place
    {
        Level levels[LEVEL_MAX];
        s32 depth;
        bool isSelected; // the line of the last page is selected
        bool isKept; // (false: the menu was not open yet)
    };

    // the pictures of the catalog, if some are missing: the menu draws them while it is open
    void OpenDrawings();
    void SetupButtons();
    void SetupTexts();
    // isSelected: the line of the level is selected, else none
    void ShowLevel(bool isSelected);
    // folders are open folders; the first page, a choice and the protection are a board
    void SetBoard(bool isFolder);
    const Entry& GetPage() const { return *m_Levels[m_Depth].page; }
    bool IsChoicePage() const { return GetPage().kind == Entry::KIND_CHOICE; }
    bool IsProtectionPage() const;
    bool IsFolderPage() const { return m_Depth > 0 && !IsChoicePage() && !IsProtectionPage(); }
    // the golden plate and the tab of a folder
    void SetTitle(const char* label);
    void SetPageBackLabel();
    void OpenPage(const Entry& page, s32 row);
    void OpenFolder(const Entry& folder, s32 row);
    // the values as a list, at the one it has
    void OpenChoice(const Entry& choice, s32 row, bool isPick);
    // a value was picked: back to the line of the choice
    void DecideChoice(s32 row);
    // to the page above, from the first page out of the menu
    void GoBack();
    void Close();
    // the lines at the place of the scroll bar
    void UpdateRows();
    // long names run while their line is selected
    void UpdateNames();

    // index: of the line in its page (INDEX_NONE: none)
    void Select(s32 index);
    // the colors of the lines
    void ShowSelection();
    // the line that is touched or under the cursor is selected; it stays selected at the other buttons
    void UpdateSelection();
    // the text for the selected line or, without one, for the page
    void ShowInfo();
    void ToggleInfo();
    void SetInfoIcon();
    // the button of the protection, if the page has it
    void ShowShield();

    void UpdateSelect();
    // the cursor keys at the end of the list: true when it has scrolled
    bool ScrollByCursor();
    // The cursor keys and A go on from the selected line at once. (The game uses the first press after a touch or after the
    // number pad only to bring the cursor back.)
    void TakeCursor();
    void Decide(s32 button);
    void DecideEntry(s32 row);

    // the board goes away and the menu ends, for the keyboard or a catalog
    void OpenWindow(const Entry& entry);
    void KeepPlace();
    // true: a line is selected there
    bool RestorePlace();

    // The board goes down with the lines and comes up with the number pad, and the same way back.
    void OpenNumber(const Entry& entry, s32 row);
    void StartLeave();
    void UpdateLeave();
    void UpdateCome();
    // the number pad moves with it
    void MoveBoard(f32 rate);
    void ShowNumber(const Entry& entry);
    void UpdateNumber();
    // from the number pad to the line that opened it
    void ReturnToLines();

    // asks before the entry is used
    void OpenConfirm(const Entry& entry);
    // goes on with what waits, if there is something: that something was not saved, or what a button has returned
    bool OpenAnswer();
    void OpenBubble(const char* file, const Message& message, bool canUndo);
    // the lines can be used again
    void CloseMessage();

    void OpenTalk(const Message& message);
    void UpdateTalk();
    // the buttons of the page
    void ShowTalkPage();
    void CloseTalk();
    void SetMode(Mode mode);

    s32 GetLineNum() const;
    // the index of a line that is shown (INDEX_NONE: empty)
    s32 GetIndex(s32 row) const;
    // the entry of a line that is shown (NULL: empty, or a value of a choice)
    const Entry* GetEntry(s32 row) const;
    // the row of the selected line (INDEX_NONE: none, or it is not shown)
    s32 GetSelectedRow() const;
    const Entry* GetSelectedEntry() const;

    LeafMenuScroll m_Scroll;
    LeafMenuNumber m_Number;
    LeafMenuTalk* m_pTalk; // (NULL: there was no talk yet)
    LeafMenuRow m_Rows[ROW_NUM];
    LeafMenuButton m_Buttons[BUTTON_NUM];
    LeafMenuInfo m_Info;
    LeafMenuDrawings m_Drawings;
    // (the letters that fit into the place)
    LeafMenuSized<LeafMenuTicker, 41> m_FolderTitle;
    LeafMenuSized<LeafMenuLabel, 12> m_Version;
    LeafMenuSized<LeafMenuLabel, 12> m_Ok;
    State m_State;
    Level m_Levels[LEVEL_MAX];
    s32 m_Depth; // the index of the open page in m_Levels
    s32 m_ShownScroll;
    s32 m_Selected; // the index of the yellow line (INDEX_NONE: none)
    Message m_Answer; // what a button or a value has returned, until it is shown (label NULL: nothing)
    Message::Next m_TalkNext; // what comes after the talk
    bool m_IsTalkShown; // (false: it is being loaded)
    Message m_Closing;
    const Entry* m_pNextNumber; // the number pad opens for this entry when the board is down (NULL: the lines come)
    const Entry* m_pNumberEntry; // the entry of the number pad (NULL: it is not there)
    const Entry* m_pNextEntry; // the entry of the keyboard or of the catalog
    s32 m_OpenRow; // the line of the number pad

    static Place s_Place;
    static const Entry* s_pNextEntry;
    static Message s_Closing;
};
} // namespace menu
} // namespace leaf
