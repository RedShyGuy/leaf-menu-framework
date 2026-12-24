// The test menu: every building block of the framework (leaf/dEntry.h) once, and what is hard for the menu: long lists,
// long texts, deep folders. It changes nothing in the game.

#include "leaf/dPlugin.h"

namespace {
// saved on the SD card
struct Settings
{
    s32 number;
    char16 name[9]; // (8 letters and the end)
    char16 message[leaf::TEXT_SIZE_MAX];
    char16 code[5];
    u8 isOn;
    u8 fruit;
    u8 isCounting;
};
Settings g_Settings;

// not saved: gone after the game was closed
s32 s_Frames;
s32 s_Changes;
s32 s_Large = leaf::NUMBER_MAX;
u8 s_Lines[12];
u8 s_IsDeepest;
u8 s_IsLong;
u8 s_LongChoice;
char16 s_Plain[13];

void CountFrame()
{
    s_Frames++;
}

void CountChange()
{
    s_Changes++;
}

leaf::Message ShowInfo()
{
    return leaf::Info("ShowInfo_Done");
}

leaf::Message ShowWarning()
{
    return leaf::Warning("ShowWarning_Done");
}

leaf::Message ShowError()
{
    return leaf::Error("ShowError_Done");
}

// (nothing is saved here: only to see the message)
leaf::Message FakeSaveError()
{
    leaf::ReportSaveError();
    return NULL;
}

leaf::Message ResetCounters()
{
    s_Frames = 0;
    s_Changes = 0;
    return NULL;
}

leaf::Message ResetSettings()
{
    g_Settings = Settings();
    return leaf::Info("ResetSettings_Done");
}

const char* const FRUITS[] = {
    "Fruit_Apple", "Fruit_Orange", "Fruit_Pear",   "Fruit_Peach",  "Fruit_Cherry",
    "Fruit_Lemon", "Fruit_Banana", "Fruit_Lychee", "Fruit_Durian", "Fruit_Coconut",
};
const char* const LONG_VALUES[] = {"LongValue_1", "LongValue_2", "LongValue_3"};

// --- texts from the keyboard: with a title and a picture each, or without them
constexpr leaf::Entry TEXT_ENTRIES[] = {
    leaf::Text("Name", g_Settings.name).Keyboard("Name_Title", leaf::ICON_ISABELLE).Help("Name_Help").OnChange(CountChange),
    leaf::Text("Message", g_Settings.message)
        .Keyboard("Message_Title", leaf::ICON_LETTER)
        .Help("Message_Help")
        .OnChange(CountChange),
    leaf::Text("Code", g_Settings.code).Keyboard("Code_Title", leaf::ICON_KEY).Help("Code_Help").OnChange(CountChange),
    leaf::Text("PlainText", s_Plain).Help("PlainText_Help"),
};

// --- values: all of them are saved
constexpr leaf::Entry VALUE_ENTRIES[] = {
    leaf::Switch("Switch", &g_Settings.isOn).Help("Switch_Help").OnChange(CountChange),
    leaf::Choice("Choice", FRUITS, &g_Settings.fruit).Help("Choice_Help").OnChange(CountChange),
    leaf::Number("Number", 100, &g_Settings.number).Help("Number_Help").OnChange(CountChange),
    leaf::Folder("Texts", TEXT_ENTRIES).Help("Texts_Help"),
    leaf::Button("ResetSettings", ResetSettings).Help("ResetSettings_Help").Confirm("ResetSettings_Ask"),
};

// --- functions
constexpr leaf::Entry MESSAGE_ENTRIES[] = {
    leaf::Button("ShowInfo", ShowInfo).Help("ShowInfo_Help"),
    leaf::Button("ShowWarning", ShowWarning).Help("ShowWarning_Help"),
    leaf::Button("ShowError", ShowError).Help("ShowError_Help"),
    leaf::Button("FakeSaveError", FakeSaveError).Help("FakeSaveError_Help"),
};
constexpr leaf::Entry FUNCTION_ENTRIES[] = {
    leaf::Folder("Messages", MESSAGE_ENTRIES).Help("Messages_Help"),
    leaf::Switch("CountFrames", &g_Settings.isCounting).Help("CountFrames_Help").EachFrame(CountFrame),
    leaf::Number("Frames", leaf::NUMBER_MAX, &s_Frames).Help("Frames_Help"),
    leaf::Number("Changes", leaf::NUMBER_MAX, &s_Changes).Help("Changes_Help"),
    leaf::Button("ResetCounters", ResetCounters).Help("ResetCounters_Help"),
};

// --- a list that scrolls (without help texts)
constexpr leaf::Entry LIST_ENTRIES[] = {
    leaf::Switch("Line_01", &s_Lines[0]),
    leaf::Switch("Line_02", &s_Lines[1]),
    leaf::Switch("Line_03", &s_Lines[2]),
    leaf::Switch("Line_04", &s_Lines[3]),
    leaf::Switch("Line_05", &s_Lines[4]),
    leaf::Switch("Line_06", &s_Lines[5]),
    leaf::Switch("Line_07", &s_Lines[6]),
    leaf::Switch("Line_08", &s_Lines[7]),
    leaf::Switch("Line_09", &s_Lines[8]),
    leaf::Switch("Line_10", &s_Lines[9]),
    leaf::Switch("Line_11", &s_Lines[10]),
    leaf::Switch("Line_12", &s_Lines[11]),
};

// --- as many folders inside each other as possible (FOLDER_DEPTH_MAX with the first page)
constexpr leaf::Entry LEVEL_7[] = {
    leaf::Switch("Deepest", &s_IsDeepest),
};
constexpr leaf::Entry LEVEL_6[] = {
    leaf::Folder("Level_7", LEVEL_7),
};
constexpr leaf::Entry LEVEL_5[] = {
    leaf::Folder("Level_6", LEVEL_6),
};
constexpr leaf::Entry LEVEL_4[] = {
    leaf::Folder("Level_5", LEVEL_5),
};
constexpr leaf::Entry LEVEL_3[] = {
    leaf::Folder("Level_4", LEVEL_4),
};
constexpr leaf::Entry LEVEL_2[] = {
    leaf::Folder("Level_3", LEVEL_3),
};

// --- texts and numbers that hardly fit
constexpr leaf::Entry LONG_FOLDER_ENTRIES[] = {
    leaf::Choice("LongChoice", LONG_VALUES, &s_LongChoice).Help("LongChoice_Help"),
};
constexpr leaf::Entry LONG_ENTRIES[] = {
    leaf::Switch("LongName", &s_IsLong).Help("LongName_Help"),
    leaf::Folder("LongFolder", LONG_FOLDER_ENTRIES).Help("LongFolder_Help"),
    leaf::Number("LargeNumber", leaf::NUMBER_MAX, &s_Large).Help("LargeNumber_Help"),
};

constexpr leaf::Entry MAIN_ENTRIES[] = {
    leaf::Folder("Values", VALUE_ENTRIES).Help("Values_Help"),
    leaf::Folder("Functions", FUNCTION_ENTRIES).Help("Functions_Help"),
    leaf::Folder("List", LIST_ENTRIES).Help("List_Help"),
    leaf::Folder("Level_2", LEVEL_2).Help("Levels_Help"),
    leaf::Folder("Long", LONG_ENTRIES).Help("Long_Help"),
};

constexpr leaf::Plugin PLUGIN = leaf::Plugin("LEAF_TEST", "Title", MAIN_ENTRIES).Settings(&g_Settings);
} // namespace

const leaf::Plugin& leaf::GetPlugin()
{
    return PLUGIN;
}
