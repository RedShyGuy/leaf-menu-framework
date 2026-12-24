#include "menu/dLeafMenuEntry.h"

#include "dDiagnose.h"
#include "script/dWordCPtr.h"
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
    return value >= 0 && value <= entry.max ? value : 0;
}

void SetValue(const Entry& entry, s32 value)
{
    if (entry.flag != NULL) {
        *entry.flag = value;
    } else if (entry.number != NULL) {
        *entry.number = value;
    } else if (entry.set != NULL) {
        entry.set(value);
    }
    Changed(entry);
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
    const Message message = entry.press != NULL ? entry.press() : NULL;
    SaveSettings();
    return message;
}

void UpdateFolder(const Entry& folder)
{
    UpdateEntries(folder, 0);
}
} // namespace entry
} // namespace menu
} // namespace leaf
