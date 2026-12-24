#pragma once

#include "types.h"

// the region of the system (nn::cfg, cached by the game) as an index
enum RegionIndex
{
    REGION_INDEX_JAPAN = 0,
    REGION_INDEX_AMERICAS = 1,
    REGION_INDEX_EUROPE = 2,
    REGION_INDEX_KOREA = 3,
    REGION_INDEX_OTHER = 4, // GetRegionIndexOf: a region of the game without an index
};

u32 GetRegionIndex();

// the region of the game (event::Region, 0..9: Japan, America English/Spanish/French, Europe English/Spanish/French/
// Italian/German, Korea) from the region and the language of the console; reads the two bytes the start code 0x11DA38
// script, file unknown.
s32 GetRegion();
