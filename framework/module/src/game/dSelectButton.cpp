#include "game/dSelectButton.h"

#include "types.h"

// 0x0097E8E0: the switch of nn::hid for it. Only PadReader::ReadLatest (0x003546F0) reads it, and nothing in the game writes
// it.
extern u8 g_Unknown97E8E0;

namespace leaf {
namespace game {
void SeparateSelectButton()
{
    g_Unknown97E8E0 = true;
}
} // namespace game
} // namespace leaf
