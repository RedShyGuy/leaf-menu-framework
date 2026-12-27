#pragma once

#include "types.h"

namespace leaf {
namespace menu {
// Comparing texts as a player types them: without looking at capitals, accents and the two Japanese alphabets.
namespace search {
// the letters a text has at most after Fold
const s32 LENGTH = 64;

// the text in simple small letters; out has room for LENGTH letters and the end
void Fold(char16* out, const char16* text);
// both are folded; an empty part is in every text
bool Contains(const char16* text, const char16* part);
} // namespace search

// names in the middle of the texts of the game start with a small letter in some languages
void Capitalize(char16* text);
} // namespace menu
} // namespace leaf
