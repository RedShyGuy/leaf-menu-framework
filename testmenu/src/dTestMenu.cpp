// The test menu: every building block of the framework (leaf/dEntry.h) once, and what is hard for the menu: long lists,
// long texts, deep folders. It changes nothing in the game.

#include "leaf/dCatalog.h"
#include "leaf/dPainter.h"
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
// --- a message that leads to the next: a question, a list, a talk, then the menu closes
const char* const TALK_LABELS[] = {"060", "062"};
constexpr leaf::Talk TALK = leaf::Talk("STR_SPNpc_name", "001", "NPC_Secretary", TALK_LABELS);

leaf::Message CloseMenu()
{
    return leaf::Close(CountChange);
}

s32 GetNoFruit()
{
    return leaf::CHOICE_NONE;
}

leaf::Message TakeFruit(s32)
{
    return leaf::Say(TALK, CloseMenu);
}

constexpr leaf::Entry CHAIN_CHOICE = leaf::Choice("Choice", FRUITS, GetNoFruit, TakeFruit).Help("Choice_Help");

leaf::Message PickFruit()
{
    return leaf::Pick(CHAIN_CHOICE);
}

leaf::Message StartChain()
{
    return leaf::Question("Chain_Ask", "Chain_Pick", PickFruit);
}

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
    leaf::Button("Chain", StartChain).Verb("Chain_Verb").Help("Chain_Help"),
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

// --- a catalog: pictures of the game, and pictures the project draws (enough of them to scroll)
const char* const FRUIT_PICTURES[] = {
    "icn_301", "icn_302", "icn_303", "icn_304", "icn_305", "icn_395", "icn_399", "icn_396", "icn_394", "icn_306",
};
const u16 COLOR_BEGIN = 100; // (below: a fruit)
constexpr u16 FRUIT_THINGS[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
constexpr u16 COLOR_THINGS[] = {
    100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115,
    116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128, 129, 130, 131,
};
constexpr leaf::CatalogGroup CATALOG_GROUPS[] = {
    leaf::CatalogGroup("Catalog_Fruits", FRUIT_THINGS),
    leaf::CatalogGroup("Catalog_Colors", COLOR_THINGS),
};

leaf::CatalogName GetThingName(u16 thing, script::IWord*)
{
    return thing < COLOR_BEGIN ? FRUITS[thing] : "Catalog_Color";
}

leaf::CatalogPicture GetThingPicture(u16 thing)
{
    return thing < COLOR_BEGIN ? leaf::CatalogPicture(FRUIT_PICTURES[thing]) : leaf::CatalogPicture(thing - COLOR_BEGIN);
}

leaf::Message PressThing(u16 thing)
{
    // (the colors do nothing: one can be pressed right after the other)
    return thing < COLOR_BEGIN ? leaf::Info("Catalog_Done") : leaf::Message(NULL);
}

bool DrawColor(s32 drawing, leaf::CatalogPixel* pixels)
{
    const s32 SIZE = leaf::Catalog::PICTURE_SIZE;
    for (s32 i = 0; i < SIZE * SIZE; i++) {
        pixels[i].r = drawing % 4 * 85;
        pixels[i].g = drawing / 4 % 4 * 85;
        pixels[i].b = drawing / 16 * 255;
        pixels[i].a = 255;
    }
    return true;
}

constexpr leaf::Catalog CATALOG = leaf::Catalog(CATALOG_GROUPS, GetThingName, GetThingPicture, PressThing)
                                      .File("Layout/ItemWin/item_icon_tex.arc")
                                      .Drawings(DrawColor, 32, 1);

// --- a painter: a small area of its own that nobody sees, the outer units cannot be painted (Pick shows what is there)
const s32 AREA_SIZE = 9;
constexpr leaf::PaintValue PAINT_VALUES[] = {
    {"Fruit_Apple", 0xE65A46, 0xC83C32}, {"Fruit_Orange", 0xFAAA3C, 0xE68C1E}, {"Fruit_Pear", 0xBED250, 0x9BB432},
    {"Fruit_Lychee", 0xE678A0, 0xC85082}, {"Painter_Nothing", 0xE1D7BE, 0xC8BEA0},
};
u8 s_Area[AREA_SIZE][AREA_SIZE];
s32 s_AreaX = AREA_SIZE / 2;
s32 s_AreaZ = AREA_SIZE / 2;

bool CanPaint(s32 x, s32 z)
{
    return x > 0 && z > 0 && x < AREA_SIZE - 1 && z < AREA_SIZE - 1;
}

leaf::Message CheckArea()
{
    return NULL;
}

void DoNothing() {}

void ShowSquare(s32) {}

bool MoveSquare(s32 x, s32 z)
{
    const s32 nextX = s_AreaX + x;
    const s32 nextZ = s_AreaZ + z;
    if (nextX < 0 || nextZ < 0 || nextX >= AREA_SIZE || nextZ >= AREA_SIZE) {
        return false;
    }
    s_AreaX = nextX;
    s_AreaZ = nextZ;
    return true;
}

bool PaintSquare(s32 value, s32 size)
{
    bool isPainted = false;
    for (s32 i = 0; i < size * size; i++) {
        const s32 x = s_AreaX + i % size - size / 2;
        const s32 z = s_AreaZ + i / size - size / 2;
        if (CanPaint(x, z)) {
            s_Area[z][x] = value;
            isPainted = true;
        }
    }
    return isPainted;
}

s32 PickValue()
{
    return CanPaint(s_AreaX, s_AreaZ) ? s_Area[s_AreaZ][s_AreaX] : leaf::PAINT_NONE;
}

void FillArea(s32 value)
{
    for (u8(&row)[AREA_SIZE] : s_Area) {
        for (u8& unit : row) {
            unit = value;
        }
    }
}

constexpr leaf::Painter PAINTER =
    leaf::Painter(PAINT_VALUES, CheckArea, DoNothing, DoNothing, ShowSquare, MoveSquare, PaintSquare, PickValue)
        .Fill("Painter_All", "Painter_All_Ask", "Painter_All_Yes", FillArea);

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
    leaf::OpenCatalog("Catalog", &CATALOG).Help("Catalog_Help"),
    leaf::OpenPainter("Painter", &PAINTER).Help("Painter_Help"),
    leaf::Folder("Level_2", LEVEL_2).Help("Levels_Help"),
    leaf::Folder("Long", LONG_ENTRIES).Help("Long_Help"),
};

constexpr leaf::Plugin PLUGIN = leaf::Plugin("LEAF_TEST", "Title", MAIN_ENTRIES).Settings(&g_Settings);
} // namespace

const leaf::Plugin& leaf::GetPlugin()
{
    return PLUGIN;
}
