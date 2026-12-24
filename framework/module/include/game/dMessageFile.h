#pragma once

#include "types.h"

namespace sead {
class Heap;
} // namespace sead

namespace leaf {
namespace game {
// Adds the message file Script/Str/<name>.umsbt of the module to the string lists of the game: script::UiMgr and
// script::StrMgr then find its texts by name and label like those of the game. The list is made like the game makes its
// own and belongs to the game from then on, which frees it with the others when it ends. heap has to live that long.
// True when the texts can be read (also when the file was added before).
bool AddMessageFile(const char* name, sead::Heap* heap);
} // namespace game
} // namespace leaf
