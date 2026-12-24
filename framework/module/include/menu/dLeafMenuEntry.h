#pragma once

#include "leaf/dEntry.h"

namespace leaf {
namespace menu {
namespace entry {
// The values of the entries: in a variable or behind the functions of the project. The setters tell the project and save
// the settings.
s32 GetValue(const Entry& entry);
// the value of a choice, always one of its texts
s32 GetChoice(const Entry& entry);
void SetValue(const Entry& entry, s32 value);
void GetText(const Entry& entry, script::IWord* text);
void SetText(const Entry& entry, const script::IWord& text);
// the label of the text the button wants to show (NULL: none)
Message Press(const Entry& entry);

// calls the functions of the entries that are on, in this folder and the ones below
void UpdateFolder(const Entry& folder);
} // namespace entry
} // namespace menu
} // namespace leaf
