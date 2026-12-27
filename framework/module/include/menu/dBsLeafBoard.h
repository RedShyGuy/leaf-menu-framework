#pragma once

#include "types.h"
#include "Button/dButtonActionControl.h"
#include "game/dLayoutFile.h"
#include "menu/dLeafMenuButton.h"
#include "menu/dLeafMenuCursor.h"
#include "menu/dLeafMenuDialog.h"
#include "menu/dLeafMenuText.h"
#include "menu/dLeafMenuTicker.h"
#include "Other/dLayout.h"
#include "Other/dMenuBase.h"

namespace leaf {
namespace menu {
// What the windows of the module have in common (BsLeafMenu, BsLeafCatalog): a board on the lower screen that comes from below
// and goes away again, with a golden plate for the title, a back button, a bubble for messages and buttons for touch and
// cursor keys. Their layouts are ours and share assets/Layout/parts; the pictures are those of the game. While a
// window is open it is in the list of the open menus, so the game opens no other one. BsLeafMenuMgr makes room on the screen and
// stops the player.
class BsLeafBoard : public ::MenuBase
{
public:
    // buttons: all of the window, those of the dialog at the end
    BsLeafBoard(LeafMenuButton* buttons, s32 buttonNum);
    virtual ~BsLeafBoard() {}

protected:
    game::LayoutFile::State ReadBoard(const char* archive);
    // the layout of the archive
    bool BuildBoard(const char* name);
    void SetupBoard();
    // The buttons are set up between these two.
    void BeginButtons();
    void EndButtons();

    // the map is gone (longer: the window comes anyway, so the player never gets stuck)
    bool IsScreenFree();
    void ShowBackground();
    void RestoreBackground();
    // The whole window moves by a frame; true: it is in place or away.
    bool MoveIn();
    bool MoveOut();
    // the place of a pane, 0: below the screen, 1: in place; returns its y
    f32 Move(const char* pane, f32 rate);

    // the golden plate grows with the title
    void SetPlate(const char* file, const char* label);
    // the arrow shows that it goes to the page before
    void SetBackLabel(const char* label, bool hasArrow);
    void SetVisible(const char* pane, bool isVisible);

    // the way of the board from below the screen
    static const s32 MOVE_FRAMES = 12;
    static constexpr f32 BOARD_DISTANCE = 250.0f;

    // (the layout needs the file until its end)
    game::LayoutFile m_File;
    ::Layout m_Layout;
    ButtonActionControl m_Control;
    LeafMenuCursor m_Cursor;
    LeafMenuDialog m_Dialog;
    s32 m_Frame;

private:
    LeafMenuButton* m_pAllButtons;
    s32 m_AllButtonNum;
    // (the letters that fit into the place)
    LeafMenuSized<LeafMenuTicker, 28> m_Title;
    LeafMenuSized<LeafMenuLabel, 12> m_Back;
    bool m_IsBgChanged;
};
} // namespace menu
} // namespace leaf
