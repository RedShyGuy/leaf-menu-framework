#pragma once

namespace leaf {
namespace game {
// The title screen is there.
bool IsTitleScreen();
// While it is paused it stays as it is: the buttons do not start the game, and the demo of the town does not begin. It is
// still drawn. Call it again to let it go on.
void PauseTitleScreen(bool isPaused);
// The game ends and starts anew.
void RestartGame();
} // namespace game
} // namespace leaf
