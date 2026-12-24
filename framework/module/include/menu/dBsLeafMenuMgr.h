#pragma once

#include "types.h"
#include "dDiagnose.h"
#include "leaf/dEntry.h"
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
    BsLeafMenuMgr() : m_State(STATE_IDLE), m_pTextEntry(NULL), m_IsReady(false), m_IsStageEnded(false), m_Timer(0) {}

    virtual oml::framework::Result Initialize();
    virtual oml::framework::Result Calc();

private:
    enum State
    {
        STATE_IDLE,
        STATE_ORDER,  // the order of the player is about to start
        STATE_MENU,   // the menu is open
        STATE_KEYBOARD, // the menu has ended for the keyboard of the game and opens again after it
        STATE_RETURN, // the map and the tabs come back
    };

    // true when the fonts and the texts are there (the game loads them during its start), else step is what is missing
    bool Prepare(DiagnoseStep* step);
    // the player gets the order to think
    void RequestMenu();
    // false: it could not be made
    bool CreateMenu();
    void OpenMenu();
    // the map and the tabs come back, if the place is still there
    void ReturnToGame();

    void UpdateIdle();
    void UpdateMenu();
    void UpdateKeyboard();
    void UpdateReturn();

    State m_State;
    const Entry* m_pTextEntry; // the entry of the keyboard
    bool m_IsReady;
    bool m_IsStageEnded; // the place has ended since the menu was opened
    u8 m_Timer; // the frames left in STATE_ORDER and STATE_RETURN
};
} // namespace menu
} // namespace leaf
