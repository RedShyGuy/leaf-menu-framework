#pragma once

#include "types.h"
#include "leaf/dEntry.h"

namespace leaf {
namespace menu {
// The keyboard of the game for the text of an entry (BsSkb, a process of the game), with a title and a picture of the
// entry. It needs so much memory of the layouts that no menu may be loaded behind it: BsLeafMenuMgr opens it when the menu
// has ended.
namespace keyboard {
// file: that of the labels of the entry; false: it could not be opened
bool Open(const char* file, const Entry& entry);
// every frame while it is open; true when it is closed, the entry has the new text then
bool Update(const Entry& entry);
} // namespace keyboard
} // namespace menu
} // namespace leaf
