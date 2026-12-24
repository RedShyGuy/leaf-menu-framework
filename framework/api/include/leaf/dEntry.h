#pragma once

#include "types.h"
#include "leaf/dIcon.h"
#include "script/dIWord.h"

namespace leaf {
// The building blocks of a menu. A menu is a table of entries; a folder is an entry with a table of its own:
//
//     constexpr leaf::Entry FUN_ENTRIES[] = {
//         leaf::Switch("Moon", &g_Settings.isMoon).EachFrame(UpdateMoon),
//         leaf::Button("Jump", Jump),
//     };
//     constexpr leaf::Entry ENTRIES[] = {
//         leaf::Number("Lucky", 777, &g_Settings.lucky).Help("Lucky_Help"),
//         leaf::Folder("Fun", FUN_ENTRIES),
//     };
//
// The first argument is always the name. All texts are labels of the message file of the project (leaf/dPlugin.h).
// What a line shows and changes is a variable of the project, or a pair of functions for values that lie in the game.

// the longest text that can be entered: 20 letters and its end
const u32 TEXT_SIZE_MAX = 21;
// the largest number that can be entered
const s32 NUMBER_MAX = 999999999;
// the folders that can be inside each other, with the first page
const s32 FOLDER_DEPTH_MAX = 8;

// What a Button tells the player: a bubble over the menu that stays until the player presses OK.
//
//     return leaf::Warning("Jump_NoRoom");
//
// The label is that of a text of up to 4 lines of about 24 letters. NULL is no message, a label alone is an Info.
struct Message
{
    enum Kind
    {
        KIND_INFO,    // blue: what has happened
        KIND_WARNING, // yellow: it did not work, or the player has to do something first; nothing is broken
        KIND_ERROR,   // red: something went wrong and can be lost
        KIND_NUM,
    };

    constexpr Message(const char* label, Kind kind = KIND_INFO) : label(label), kind(kind) {}

    const char* label;
    Kind kind;
};
constexpr Message Info(const char* label)
{
    return Message(label, Message::KIND_INFO);
}
constexpr Message Warning(const char* label)
{
    return Message(label, Message::KIND_WARNING);
}
constexpr Message Error(const char* label)
{
    return Message(label, Message::KIND_ERROR);
}

struct Entry
{
    enum Kind
    {
        KIND_SWITCH, // a press turns it on or off
        KIND_CHOICE, // a press opens the list of the values
        KIND_NUMBER, // a press opens the number pad
        KIND_TEXT,   // a press opens the keyboard
        KIND_BUTTON, // a press calls a function
        KIND_FOLDER, // a press opens a page with more entries
    };

    // --- what every entry can have, e.g. leaf::Switch(...).Help("Moon_Help").OnChange(StartMoon)

    // what the entry does, in simple words: up to 4 lines, shown on the upper screen while the line is
    // selected
    constexpr Entry Help(const char* label) const
    {
        Entry entry = *this;
        entry.helpLabel = label;
        return entry;
    }
    // called after the player has changed the value in the menu (not when the settings are loaded: Plugin::OnStart)
    constexpr Entry OnChange(void (*function)()) const
    {
        Entry entry = *this;
        entry.onChange = function;
        return entry;
    }
    // Switch, Choice and Number: called in every frame while the value is not 0, also with a closed menu and before the
    // town is loaded (so the player and other things of the game can be missing)
    constexpr Entry EachFrame(void (*function)()) const
    {
        Entry entry = *this;
        entry.eachFrame = function;
        return entry;
    }
    // Text: what stands above the keyboard, e.g. "Enter your name!" (about 25 letters), and the picture beside it. Without
    // it the title is the name of the entry.
    constexpr Entry Keyboard(const char* title, Icon picture) const
    {
        Entry entry = *this;
        entry.titleLabel = title;
        entry.icon = picture;
        return entry;
    }
    // Button: asks before it calls the function, for what cannot be undone. label: what will happen, up to 3 lines of about
    // 24 letters (the menu adds that it cannot be undone). The button for yes has the name of the entry.
    constexpr Entry Confirm(const char* label) const
    {
        Entry entry = *this;
        entry.confirmLabel = label;
        return entry;
    }

    // --- for the framework: made by the functions below

    Kind kind = KIND_BUTTON;
    const char* label = NULL;
    const char* helpLabel = NULL;
    void (*onChange)() = NULL;
    void (*eachFrame)() = NULL;
    // the value: one of the variables or the functions
    u8* flag = NULL;
    s32* number = NULL;
    s32 (*get)() = NULL;
    void (*set)(s32 value) = NULL;
    s32 max = 0;
    const char* const* valueLabels = NULL;
    // KIND_TEXT: the variable or the functions
    char16* text = NULL;
    void (*getText)(script::IWord* text) = NULL;
    void (*setText)(const script::IWord& text) = NULL;
    u32 textSize = 0; // with its end
    const char* titleLabel = NULL;
    Icon icon = ICON_PENCIL_GREEN;
    // KIND_BUTTON
    Message (*press)() = NULL;
    const char* confirmLabel = NULL;
    // KIND_FOLDER
    const Entry* entries = NULL;
    s32 entryNum = 0;
};

namespace detail {
constexpr Entry MakeEntry(Entry::Kind kind, const char* label)
{
    Entry entry;
    entry.kind = kind;
    entry.label = label;
    return entry;
}

constexpr Entry MakeValue(Entry::Kind kind, const char* label, s32 max, s32 (*get)(), void (*set)(s32 value))
{
    Entry entry = MakeEntry(kind, label);
    entry.max = max;
    entry.get = get;
    entry.set = set;
    return entry;
}
} // namespace detail

// off (0) or on (1)
constexpr Entry Switch(const char* label, u8* value)
{
    Entry entry = detail::MakeEntry(Entry::KIND_SWITCH, label);
    entry.max = 1;
    entry.flag = value;
    return entry;
}
constexpr Entry Switch(const char* label, s32 (*get)(), void (*set)(s32 value))
{
    return detail::MakeValue(Entry::KIND_SWITCH, label, 1, get, set);
}

// One of several values with a text each, picked from a list. The first one (0) should be that of the original game. For
// two values that mean off and on take a Switch: it needs only one press.
template <u32 N>
constexpr Entry Choice(const char* label, const char* const (&valueLabels)[N], u8* value)
{
    static_assert(N <= 256, "too many values");
    Entry entry = detail::MakeEntry(Entry::KIND_CHOICE, label);
    entry.max = N - 1;
    entry.valueLabels = valueLabels;
    entry.flag = value;
    return entry;
}
template <u32 N>
constexpr Entry Choice(const char* label, const char* const (&valueLabels)[N], s32 (*get)(), void (*set)(s32 value))
{
    Entry entry = detail::MakeValue(Entry::KIND_CHOICE, label, N - 1, get, set);
    entry.valueLabels = valueLabels;
    return entry;
}

// a number from 0 to max (at most NUMBER_MAX)
constexpr Entry Number(const char* label, s32 max, s32* value)
{
    Entry entry = detail::MakeEntry(Entry::KIND_NUMBER, label);
    entry.max = max;
    entry.number = value;
    return entry;
}
constexpr Entry Number(const char* label, s32 max, s32 (*get)(), void (*set)(s32 value))
{
    return detail::MakeValue(Entry::KIND_NUMBER, label, max, get, set);
}

// A text the player types on the keyboard of the game: a name, a greeting, a code... It has room for one letter less than
// the size of the variable: char16 name[9] takes 8 letters. The keyboard starts with the old text and never gives an empty
// one. .Keyboard(title, icon) sets what stands above it.
template <u32 SIZE>
constexpr Entry Text(const char* label, char16 (&text)[SIZE])
{
    static_assert(SIZE >= 2 && SIZE <= TEXT_SIZE_MAX, "a text has 1 to 20 letters and its end");
    Entry entry = detail::MakeEntry(Entry::KIND_TEXT, label);
    entry.text = text;
    entry.textSize = SIZE;
    return entry;
}
// letterMax: at most TEXT_SIZE_MAX - 1. The word of get is empty before the call.
constexpr Entry Text(const char* label, u32 letterMax, void (*get)(script::IWord* text),
                     void (*set)(const script::IWord& text))
{
    Entry entry = detail::MakeEntry(Entry::KIND_TEXT, label);
    entry.getText = get;
    entry.setText = set;
    entry.textSize = letterMax < TEXT_SIZE_MAX ? letterMax + 1 : TEXT_SIZE_MAX;
    return entry;
}

// Something that is done once. The function returns a message (leaf::Info, leaf::Warning, leaf::Error), e.g. why it did not
// work, or NULL for none. The player has to close it, so only show one that is worth it.
constexpr Entry Button(const char* label, Message (*press)())
{
    Entry entry = detail::MakeEntry(Entry::KIND_BUTTON, label);
    entry.press = press;
    return entry;
}

// a page with more entries; it scrolls when there are more than fit (at most FOLDER_DEPTH_MAX inside each other)
template <u32 N>
constexpr Entry Folder(const char* label, const Entry (&entries)[N])
{
    Entry entry = detail::MakeEntry(Entry::KIND_FOLDER, label);
    entry.entries = entries;
    entry.entryNum = N;
    return entry;
}
} // namespace leaf
