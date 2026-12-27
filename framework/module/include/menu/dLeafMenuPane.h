#pragma once

#include "types.h"
#include "Other/dLayout.h"

namespace leaf {
namespace menu {
// Changes of the panes of our layouts (assets/Layout/*.json), by their names.
namespace pane {
void SetVisible(::Layout& layout, const char* name, bool isVisible);
// a pill of mklayout.py: two round ends and the middle
void SetPillWidth(::Layout& layout, const char* name, f32 width);
// a panel of mklayout.py: a strip with two round corners above (T) and below (B), and the middle (C); parts: those it has
void SetPanelWidth(::Layout& layout, const char* name, f32 width, const char* parts);
// the colors (0xRRGGBB) of a panel with all its parts
void SetPanelColor(::Layout& layout, const char* name, u32 top, u32 bottom);
// a bubble pops up: a little larger than it is, then its size (frame 0: away, POP_FRAMES: in place)
const s32 POP_FRAMES = 7;
void SetPopFrame(nw::lyt::Pane* pane, s32 frame);
} // namespace pane
} // namespace menu
} // namespace leaf
