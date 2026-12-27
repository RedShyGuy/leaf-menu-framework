#pragma once

#include "leaf/dCatalog.h"
#include "leaf/dEntry.h"

namespace leaf {
namespace menu {
namespace entry {
// The values of the entries: in a variable or behind the functions of the project. The setters tell the project and save
// the settings.
s32 GetValue(const Entry& entry);
// the value of a choice: one of its texts or CHOICE_NONE
s32 GetChoice(const Entry& entry);
// (what the project wants to tell the player about it; label NULL: nothing)
Message SetValue(const Entry& entry, s32 value);
void GetText(const Entry& entry, script::IWord* text);
void SetText(const Entry& entry, const script::IWord& text);
// what the button wants to show
Message Press(const Entry& entry);
// a function of a message (NULL: nothing happens)
Message Call(Message::Next next);

// whether all switches of this folder are on
bool IsAllOn(const Entry& folder);

// the first catalog in this folder and the ones below that has pictures the project draws (NULL: none)
const Entry* FindDrawings(const Entry& folder);

// the name of a thing of a catalog; a word of CATALOG_NAME_LENGTH has room for all of them
const u32 CATALOG_NAME_LENGTH = 65;
void ReadCatalogName(script::IWord* name, const Catalog& catalog, u16 item);

// calls the functions of the entries that are on, in this folder and the ones below
void UpdateFolder(const Entry& folder);
} // namespace entry
} // namespace menu
} // namespace leaf
