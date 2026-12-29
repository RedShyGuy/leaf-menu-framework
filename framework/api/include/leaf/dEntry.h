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

struct Entry;
struct Talk;
struct Catalog;
struct Painter;

// What the function of a Button, a Switch, a Choice or a Number returns: what the menu does next. Mostly a bubble over the menu that stays until
// the player presses OK, or NULL for nothing:
//
//     return leaf::Warning("Jump_NoRoom");
//
// One can lead to the next, so the menu can ask for everything it needs before something is changed:
//
//     leaf::Message Fly() { ... return leaf::Info("Jump_Done"); }
//     leaf::Message Jump() { return leaf::Question("Jump_HasNoWings", "Jump_Fly", Fly); }
struct Message
{
    enum Kind
    {
        KIND_INFO,    // blue: what has happened
        KIND_WARNING, // yellow: it did not work, or the player has to do something first; nothing is broken
        KIND_ERROR,   // red: something went wrong and can be lost
        KIND_NUM,     // (the kinds of bubbles)
        KIND_QUESTION = KIND_NUM,
        KIND_PICK,
        KIND_TALK,
        KIND_CLOSE,
    };
    typedef Message (*Next)();

    // a label alone is an Info, NULL is no message
    constexpr Message(const char* label, Kind kind = KIND_INFO, Next next = NULL) : label(label), kind(kind), next(next) {}
    constexpr bool IsNone() const { return label == NULL && kind < KIND_NUM; }

    // --- for the framework: made by the functions below
    const char* label;
    Kind kind;
    const char* yesLabel = NULL;  // KIND_QUESTION
    Next next;                    // the bubbles, KIND_QUESTION, KIND_TALK
    const Entry* choice = NULL;   // KIND_PICK
    const Talk* talk = NULL;      // KIND_TALK
    void (*function)() = NULL;    // KIND_CLOSE
    s32 gameMenu = MENU_NONE;     // KIND_CLOSE: the menu of the game that comes before the function

    static const s32 MENU_NONE = -1;
};
// The labels are those of texts of up to 4 lines of about 24 letters. The function is called after OK, e.g. to tell the player
// what is going to happen before the menu closes.
constexpr Message Info(const char* label, Message::Next next = NULL)
{
    return Message(label, Message::KIND_INFO, next);
}
constexpr Message Warning(const char* label, Message::Next next = NULL)
{
    return Message(label, Message::KIND_WARNING, next);
}
constexpr Message Error(const char* label, Message::Next next = NULL)
{
    return Message(label, Message::KIND_ERROR, next);
}
// Asks with two buttons: Cancel, and one with the text yesLabel (a verb is easier to understand than "Yes"), which calls the
// function. (To ask before every press of a button: Entry::Confirm.)
constexpr Message Question(const char* label, const char* yesLabel, Message::Next yes)
{
    Message message(label, Message::KIND_QUESTION);
    message.yesLabel = yesLabel;
    message.next = yes;
    return message;
}
// Opens the list of a Choice that is in no folder, e.g. as the answer to a question. The player picks a value or goes back.
constexpr Message Pick(const Entry& choice)
{
    Message message(NULL, Message::KIND_PICK);
    message.choice = &choice;
    return message;
}
// Somebody of the game says something in the talk window on the upper screen. The function is called at the end, also when the
// player skips the talk or it cannot be shown.
constexpr Message Say(const Talk& talk, Message::Next end = NULL)
{
    Message message(NULL, Message::KIND_TALK);
    message.talk = &talk;
    message.next = end;
    return message;
}
// Closes the menu. The function is called when the player can move again, e.g. to go to another place. (It is not called when
// the place ends before.)
constexpr Message Close(void (*function)())
{
    Message message(NULL, Message::KIND_CLOSE);
    message.function = function;
    return message;
}

// Closes the menu and opens one of the game (BsMenuMgr::Menu), e.g. its clock, while the player waits. The function is called when it
// is closed and the player can move again, also if it could not be opened. Only for menus that need nothing prepared.
constexpr Message OpenGameMenu(s32 menu, void (*function)() = NULL)
{
    Message message = Close(function);
    message.gameMenu = menu;
    return message;
}

// A talk with the original words of the game, in the language of the player: messages of one of its talk files
// (Script/Talk/<file>.umsbt), one after the other. The names of the player and the town are filled in. The special characters
// (nameFile STR_SPNpc_name) speak with their own voice, the others are silent.
//
//     const char* const LABELS[] = {"001", "002"};
//     constexpr leaf::Talk TALK = leaf::Talk("STR_SPNpc_name", "001", "NPC_Secretary", LABELS);
struct Talk
{
    // nameFile, nameLabel: who speaks, a text of a string file of the game (Script/Str)
    template <u32 N>
    constexpr Talk(const char* nameFile, const char* nameLabel, const char* file, const char* const (&labels)[N])
        : nameFile(nameFile), nameLabel(nameLabel), file(file), labels(labels), labelNum(N)
    {
    }

    const char* nameFile;
    const char* nameLabel;
    const char* file;
    const char* const* labels;
    s32 labelNum;
};

// for the get of a Choice: none of the values is picked
const s32 CHOICE_NONE = -1;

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
        KIND_CATALOG, // a press opens a window with pictures (leaf/dCatalog.h)
        KIND_PAINTER, // a press opens a window for painting the ground (leaf/dPainter.h)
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

    // Button: what stands on it, up to about 8 letters. Without it: "Start".
    constexpr Entry Verb(const char* label) const
    {
        Entry entry = *this;
        entry.verbLabel = label;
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
    Message (*setWithMessage)(s32 value) = NULL; // KIND_SWITCH, KIND_CHOICE, KIND_NUMBER: instead of set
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
    const char* verbLabel = NULL;
    // KIND_FOLDER
    const Entry* entries = NULL;
    s32 entryNum = 0;
    // KIND_CATALOG
    const Catalog* catalog = NULL;
    // KIND_PAINTER
    const Painter* painter = NULL;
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
// The same, but set returns a message like the function of a Button, e.g. a question before something is turned off (then get
// has to go on returning the old value until the answer), or NULL for none.
constexpr Entry Switch(const char* label, s32 (*get)(), Message (*set)(s32 value))
{
    Entry entry = detail::MakeValue(Entry::KIND_SWITCH, label, 1, get, NULL);
    entry.setWithMessage = set;
    return entry;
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

// The same, but set returns a message like the function of a Button, e.g. why the value cannot be changed now (then get has
// to go on returning the old one), or NULL for none. get can return CHOICE_NONE.
template <u32 N>
constexpr Entry Choice(const char* label, const char* const (&valueLabels)[N], s32 (*get)(), Message (*set)(s32 value))
{
    Entry entry = detail::MakeValue(Entry::KIND_CHOICE, label, N - 1, get, NULL);
    entry.valueLabels = valueLabels;
    entry.setWithMessage = set;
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
// The same, but set returns a message like the function of a Button, e.g. why the number cannot be changed now, or NULL for none.
constexpr Entry Number(const char* label, s32 max, s32 (*get)(), Message (*set)(s32 value))
{
    Entry entry = detail::MakeValue(Entry::KIND_NUMBER, label, max, get, NULL);
    entry.setWithMessage = set;
    return entry;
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

// Something that is done once. The function returns a message (struct Message), e.g. why it did not work, or NULL for none. The
// player has to close it, so only show one that is worth it.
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
