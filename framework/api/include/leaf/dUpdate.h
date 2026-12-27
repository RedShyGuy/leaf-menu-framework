#pragma once

#include "types.h"

namespace leaf {
// Whether the menu looks for a new release on the title screen (it does at first). For an entry of a project with
// UPDATE_REPOSITORY:
//
//     leaf::Switch("Updates", leaf::IsUpdateSearched, leaf::SetUpdateSearched).Help("Updates_Help")
s32 IsUpdateSearched();
void SetUpdateSearched(s32 value);
} // namespace leaf
