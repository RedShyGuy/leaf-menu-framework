#pragma once

namespace leaf {
namespace game {
// START and SELECT are the same button for the game: nn::hid reports SELECT as START (nn::hidlow::GatherStartAndSelect),
// so both open the menu that saves. After this call SELECT is a button of its own (Controller::SELECT). The game never
// asks for it, so only our menu uses it, and only START saves.
void SeparateSelectButton();
} // namespace game
} // namespace leaf
