#pragma once

#include "types.h"

namespace leaf {
namespace menu {
// The game writes the reading of a Japanese word (ruby) as a tag before the word. Whoever goes through a text letter by letter
// must take the tag, the reading and the word as one.
namespace tag {
// behind the letter, or behind the tag and the word it belongs to
const char16* Next(const char16* text);
bool IsTag(const char16* text);
// the length up to the end, with the tags (IWord::GetLength stops in the middle of a tag)
s32 GetLength(const char16* text);
// removes the readings, the words stay
void Remove(char16* text);
} // namespace tag
} // namespace menu
} // namespace leaf
