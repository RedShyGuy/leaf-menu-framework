#pragma once

#include "types.h"

namespace nw::font {
class Font;
} // namespace nw::font

namespace sead {
template <int N> class FixedSafeString;
} // namespace sead

namespace font {
enum FontID
{
    GARDEN_MSG_16 = 0,
    GARDEN_RUBY = 1,
    GARDEN_NO = 2,
    GARDEN_NO_F16 = 3,
    GARDEN_PLUS_JIS_LEVEL1 = 4,
};

// The fonts of the game, "Font/<name>.bcfnt" from the ROM: four that stay loaded and one (GardenPlus_JisLevel1) that is
// loaded into the heap of the photos on request (the photos free their buffers for it). A singleton whose
class Mgr
{
public:
    Mgr() = delete; // (the class is larger, only what is used is here)
    // NULL if the font is not ready
    const nw::font::Font* GetFont(FontID font) const;
    const sead::FixedSafeString<32>* GetFontName(FontID font) const;

    static Mgr* s_pInstance;
};
} // namespace font
