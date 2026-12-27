#include "menu/dLeafMenuEntry.h"

#include "dDiagnose.h"
#include "leaf/dPlugin.h"
#include "menu/dLeafMenuSearch.h"
#include "menu/dLeafMenuTag.h"
#include "menu/dLeafMenuText.h"
#include "script/dWordCPtr.h"
#include "script/dWordFix.h"
#include "script/dWordPtr.h"
#include "settings/dSettings.h"

namespace leaf {
namespace menu {
namespace entry {
namespace {
void SaveSettings()
{
    if (!settings::SaveChanges()) {
        Diagnose(DIAGNOSE_SETTINGS);
    }
}

void Changed(const Entry& entry)
{
    if (entry.onChange != NULL) {
        entry.onChange();
    }
    SaveSettings();
}

void UpdateEntries(const Entry& folder, s32 depth)
{
    for (s32 i = 0; i < folder.entryNum; i++) {
        const Entry& entry = folder.entries[i];
        if (entry.kind == Entry::KIND_FOLDER) {
            // (deeper ones cannot be opened)
            if (depth + 1 < FOLDER_DEPTH_MAX) {
                UpdateEntries(entry, depth + 1);
            }
        } else if (entry.eachFrame != NULL && GetValue(entry) != 0) {
            entry.eachFrame();
        }
    }
}
} // namespace

s32 GetValue(const Entry& entry)
{
    if (entry.flag != NULL) {
        return *entry.flag;
    }
    if (entry.number != NULL) {
        return *entry.number;
    }
    return entry.get != NULL ? entry.get() : 0;
}

s32 GetChoice(const Entry& entry)
{
    const s32 value = GetValue(entry);
    return value == CHOICE_NONE || (value >= 0 && value <= entry.max) ? value : 0;
}

Message SetValue(const Entry& entry, s32 value)
{
    Message message = NULL;
    if (entry.flag != NULL) {
        *entry.flag = value;
    } else if (entry.number != NULL) {
        *entry.number = value;
    } else if (entry.set != NULL) {
        entry.set(value);
    } else if (entry.setWithMessage != NULL) {
        message = entry.setWithMessage(value);
    }
    Changed(entry);
    return message;
}

void GetText(const Entry& entry, script::IWord* text)
{
    if (entry.text != NULL) {
        text->Copy(script::WordCPtr(entry.text, entry.textSize));
    } else if (entry.getText != NULL) {
        entry.getText(text);
    }
}

void SetText(const Entry& entry, const script::IWord& text)
{
    if (entry.text != NULL) {
        script::WordPtr word(entry.text, entry.textSize);
        word.Copy(text);
    } else if (entry.setText != NULL) {
        entry.setText(text);
    }
    Changed(entry);
}

Message Press(const Entry& entry)
{
    return Call(entry.press);
}

Message Call(Message::Next next)
{
    const Message message = next != NULL ? next() : NULL;
    SaveSettings();
    return message;
}

bool IsAllOn(const Entry& folder)
{
    for (s32 i = 0; i < folder.entryNum; i++) {
        const Entry& entry = folder.entries[i];
        if (entry.kind == Entry::KIND_SWITCH && GetValue(entry) == 0) {
            return false;
        }
    }
    return true;
}

const Entry* FindDrawings(const Entry& folder)
{
    for (s32 i = 0; i < folder.entryNum; i++) {
        const Entry& entry = folder.entries[i];
        if (entry.kind == Entry::KIND_CATALOG && entry.catalog->draw != NULL) {
            return &entry;
        }
        const Entry* found = entry.kind == Entry::KIND_FOLDER ? FindDrawings(entry) : NULL;
        if (found != NULL) {
            return found;
        }
    }
    return NULL;
}

void ReadCatalogName(script::IWord* name, const Catalog& catalog, u16 item)
{
    name->Clear();
    const CatalogName text = catalog.getName(item, name);
    if (text.label != NULL) {
        ReadText(name, GetPlugin().messageFile, text.label);
    } else {
        tag::Remove(name->GetWord());
    }
    if (text.ending != NULL) {
        script::WordFix<CATALOG_NAME_LENGTH> ending;
        ReadText(&ending, GetPlugin().messageFile, text.ending);
        name->Append(ending);
    }
    Capitalize(name->GetWord());
}

void UpdateFolder(const Entry& folder)
{
    UpdateEntries(folder, 0);
}
} // namespace entry
} // namespace menu
} // namespace leaf
