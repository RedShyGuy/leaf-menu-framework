#pragma once

namespace leaf {
namespace game {
// The lower screen of the game: the town map (or the room) and the tabs. They go out for a menu and come back after it,
// as for the menus of the game (BsMenuMain::Trans_FilterIn / Trans_FilterOut).
void HideGameScreen();
// the map is gone
bool IsGameScreenHidden();
// the player leaves the place (also when the connection is lost): the game ends all menus itself and allows no new one
// until the next place is there
bool IsStageEnding();
// there are tabs that can come back
bool HasTabs();
// (the tabs end the order of the player to think when they are back)
void ShowGameScreen();
} // namespace game
} // namespace leaf
