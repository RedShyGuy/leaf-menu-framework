#pragma once

#include "types.h"
#include "dDiagnose.h"
#include "leaf/dEntry.h"
#include "game/dProcessTable.h"
#include "Other/dBase.h"

namespace leaf {
namespace menu {
// The manager of the menus of the module: a process without a parent, so it lives as long as the game. It loads what
// all menus share and opens the menu when its buttons are pressed: first the player gets the order to think, as when a
// menu of the game opens, then the map and the tabs of the lower screen make room and the menu is made. After the menu
// they come back, and the player goes on. When the player leaves the place meanwhile (in multiplayer others can cause it),
// the game ends the menu; then the screen of the old place is left alone.
class BsLeafMenuMgr : public ::Base
{
public:
    BsLeafMenuMgr() : m_State(STATE_IDLE), m_pEntry(NULL), m_pTextEntry(NULL), m_Closing(NULL), m_IsReady(false), m_IsBuilding(false), m_IsStageEnded(false), m_Timer(0) {}

    virtual oml::framework::Result Initialize();
    virtual oml::framework::Result Finalize();
    virtual oml::framework::Result Calc();

private:
    enum State
    {
        STATE_IDLE,
        STATE_ORDER,  // the order of the player is about to start
        STATE_MENU,   // the menu is open
        // the menu has ended for another window and opens again after it
        STATE_CATALOG,
        STATE_BUILDER,
        STATE_PAINTER,
        STATE_KEYBOARD, // (that of the game; for a text or the search of the catalog)
        STATE_GAME_MENU, // the menu has ended for one of the game (leaf::OpenGameMenu)
        STATE_RETURN, // the map and the tabs come back
    };

    // true when the fonts and the texts are there (the game loads them during its start), else step is what is missing
    bool Prepare(DiagnoseStep* step);
    // the player gets the order to think
    void RequestMenu();
    // makes the menu or the catalog; if it does not work, the player goes on
    void OpenWindow(game::ProcName name, State state);
    bool CreateWindow(game::ProcName name);
    void OpenKeyboard(const char* file, const Entry& entry);
    // the menu, or the catalog, its builder or the painter again if everything was closed from there: who builds something opens them all the
    // time
    void OpenMenu();
    // the window that OpenMenu opens
    State GetNextState() const;
    // after the last window: the menu of the game that was asked for, or back to the game
    void EndWindows();
    // the map and the tabs come back, if the place is still there
    void ReturnToGame();

    void UpdateIdle();
    void UpdateMenu();
    void UpdateCatalog();
    void UpdateBuilder();
    void UpdatePainter();
    void UpdateKeyboard();
    void UpdateGameMenu();
    void UpdateReturn();
    // the player can move again: calls the function the menu was closed for
    void EndReturn();

    State m_State;
    const Entry* m_pEntry; // the entry of the keyboard or of the catalog (NULL: the menu was closed last)
    const Entry* m_pTextEntry; // what the keyboard is open for
    Message m_Closing; // what the menu was closed for (Message::IsNone: nothing)
    bool m_IsReady;
    bool m_IsBuilding; // the builder of the catalog was closed last
    bool m_IsStageEnded; // the place has ended since the menu was opened
    u8 m_Timer; // the frames left in STATE_ORDER and STATE_RETURN
};
} // namespace menu
} // namespace leaf
