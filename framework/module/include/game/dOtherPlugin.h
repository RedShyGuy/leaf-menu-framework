#pragma once

namespace leaf {
namespace game {
// Luma3DS has loaded a 3GX plugin into the memory of the game. It changes the code of the game as well, and both together can
// crash it.
bool IsPluginLoaded();
} // namespace game
} // namespace leaf
