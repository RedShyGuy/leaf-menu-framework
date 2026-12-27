#include "menu/dLeafMenuSearch.h"

namespace leaf {
namespace menu {
namespace {
const char16 LATIN_BEGIN = 0xC0;
const char16 LATIN_END = 0x100;
const char16 LATIN_SMALL_BEGIN = 0xE0;
const char16 LATIN_DIVIDE = 0xF7;
const char16 LATIN_LAST = 0xFF; // (its capital is not in this block)
const char16 CAPITAL_DISTANCE = 0x20;
// the letters of 0xC0 to 0xDF and 0xE0 to 0xFF without their accents
const char SIMPLE_LETTERS[] = "aaaaaaaceeeeiiiidnooooo/ouuuuyps"
                              "aaaaaaaceeeeiiiidnooooo/ouuuuypy";
static_assert(sizeof(SIMPLE_LETTERS) - 1 == LATIN_END - LATIN_BEGIN, "a letter is missing");
const char16 LATIN_SHARP_S = 0xDF;
const char16 LATIN_AE = 0xC6;
const char16 LATIN_OE = 0x152; // (and the small one behind it)
const char16 KATAKANA_BEGIN = 0x30A1;
const char16 KATAKANA_END = 0x30F7;
const char16 KANA_DISTANCE = 0x60;

bool IsLatin(char16 letter)
{
    return letter >= LATIN_BEGIN && letter < LATIN_END;
}
} // namespace

namespace search {
void Fold(char16* out, const char16* text)
{
    s32 length = 0;
    for (; *text != 0 && length < LENGTH - 1; text++) {
        const char16 letter = *text;
        if (letter >= 'A' && letter <= 'Z') {
            out[length++] = letter + CAPITAL_DISTANCE;
        } else if (IsLatin(letter)) {
            out[length++] = SIMPLE_LETTERS[letter - LATIN_BEGIN];
            // (the letters that are two)
            if (letter == LATIN_AE || letter == LATIN_AE + CAPITAL_DISTANCE) {
                out[length++] = 'e';
            } else if (letter == LATIN_SHARP_S) {
                out[length++] = 's';
            }
        } else if (letter == LATIN_OE || letter == LATIN_OE + 1) {
            out[length++] = 'o';
            out[length++] = 'e';
        } else if (letter >= KATAKANA_BEGIN && letter < KATAKANA_END) {
            out[length++] = letter - KANA_DISTANCE;
        } else {
            out[length++] = letter;
        }
    }
    // (a space at the end is a slip)
    while (length > 0 && out[length - 1] == ' ') {
        length--;
    }
    out[length] = 0;
}

bool Contains(const char16* text, const char16* part)
{
    for (;; text++) {
        s32 i = 0;
        while (part[i] != 0 && text[i] == part[i]) {
            i++;
        }
        if (part[i] == 0) {
            return true;
        }
        if (*text == 0) {
            return false;
        }
    }
}
} // namespace search

void Capitalize(char16* text)
{
    const bool isSmall = *text >= 'a' && *text <= 'z';
    const bool isSmallLatin = *text >= LATIN_SMALL_BEGIN && *text < LATIN_LAST && *text != LATIN_DIVIDE;
    if (isSmall || isSmallLatin) {
        *text -= CAPITAL_DISTANCE;
    } else if (*text == LATIN_OE + 1) {
        *text = LATIN_OE;
    }
}
} // namespace menu
} // namespace leaf
