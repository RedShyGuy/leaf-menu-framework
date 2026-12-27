#pragma once

#include "types.h"
#include "leaf/dEntry.h"
#include "script/dIWord.h"

namespace leaf {
// A window with many things as pictures, like the furniture list of Happy Home Designer: a button for every group, a page
// of pictures that scrolls, and a search. A press uses a thing and the window stays open for the next one.
//
//     const u16 FRUITS[] = {0x2018, 0x2019};
//     constexpr leaf::CatalogGroup GROUPS[] = {leaf::CatalogGroup("Fruits", FRUITS)};
//     constexpr leaf::Catalog ITEMS = leaf::Catalog(GROUPS, GetName, GetPicture, Drop).File("Layout/ItemWin/item_icon_tex.arc");
//     ... leaf::OpenCatalog("Items", &ITEMS)
//
// What a thing is, only the project knows: the framework hands its number back.

const s32 CATALOG_GROUP_MAX = 9;
// in the things of a group: an empty place. (a page has rows of 7: so each kind can begin a row of its own)
const u16 CATALOG_GAP = 0xFFFF;

struct CatalogGroup
{
    // items: the numbers of the things; the first one is the picture of the group, if it has none of its own
    template <u32 N>
    constexpr CatalogGroup(const char* label, const u16 (&items)[N]) : label(label), items(items), itemNum(N), picture(items[0])
    {
    }
    constexpr CatalogGroup Picture(u16 item) const
    {
        CatalogGroup group = *this;
        group.picture = item;
        return group;
    }

    const char* label;
    const u16* items;
    s32 itemNum;
    u16 picture;
};

// The name of a thing: a label of the message file of the project, and one of a text that follows it, as in "Tree, stage 1"
// (NULL: none). Without a label (NULL) the function has written the name into its word.
struct CatalogName
{
    constexpr CatalogName(const char* label, const char* ending = NULL) : label(label), ending(ending) {}

    const char* label;
    const char* ending;
};

// The picture of a thing (32x32), and a small one in its corner.
struct CatalogPicture
{
    static const s32 NOT_DRAWN = -1;

    // file: a texture of the file of the catalog, without .bclim
    explicit constexpr CatalogPicture(const char* file) : file(file), drawing(NOT_DRAWN), small(NULL) {}
    // drawing: a number for Catalog::Draw. Things can share a drawing.
    explicit constexpr CatalogPicture(s32 drawing, const char* small = NULL) : file(NULL), drawing(drawing), small(small) {}

    const char* file;
    s32 drawing;
    const char* small; // (NULL: none)
};

// (a pixel is visible or not: a below 128 is transparent)
struct CatalogPixel
{
    u8 r;
    u8 g;
    u8 b;
    u8 a;
};

// Building with the things of a catalog: a window of its own, in which the player moves a square of the place and puts things
// there, takes them away or copies them. The framework has the window and the keys, the project does everything in the place.
struct CatalogBuilder
{
    static const s32 SIZE_LARGEST = 5;

    // why building does not work here (NULL: it works)
    Message (*check)();
    // the window opens and closes (end: also when the place ends). isBack: the player only picked another thing in the catalog
    // and goes on building, so the square should still be where it was
    void (*begin)(bool isBack);
    void (*end)();
    // in every frame while the window is open: shows the square. size: its units in both directions (1, 3 or 5), item: what
    // would be put there, isReplacing: the player wants to replace what is there
    void (*update)(u16 item, s32 size, bool isReplacing);
    // moves the square, x to the right and z to the front (-1 to 1); false: it is at the edge
    bool (*move)(s32 x, s32 z);
    // puts the thing on the free units of the square (isReplacing: also on the others, where it can be), or takes away what is
    // there; false: there was nothing to do
    bool (*place)(u16 item, s32 size, bool isReplacing);
    bool (*remove)(s32 size);
    // the thing in the middle of the square (CATALOG_GAP: none that can be put somewhere else)
    u16 (*copy)();
};

struct Catalog
{
    static const s32 PICTURE_SIZE = 32;
    // the numbers of the drawings are below this
    static const s32 DRAWING_MAX = 96;

    // (a name has at most 32 letters)
    typedef CatalogName (*GetName)(u16 item, script::IWord* name);
    typedef CatalogPicture (*GetPicture)(u16 item);
    // what a press does. A message like that of a Button; Pick and Say are not possible here.
    typedef Message (*Press)(u16 item);
    // Draws a picture: 32 lines of 32 pixels, from the top. Called in every frame until it returns true, so it can take its
    // time without stopping the game. The current heap is that of the menus.
    // Each picture is only drawn once: then it is in a file on the SD card. One that stays empty is tried again the next time.
    typedef bool (*Draw)(s32 drawing, CatalogPixel* pixels);

    template <u32 N>
    constexpr Catalog(const CatalogGroup (&groups)[N], GetName getName, GetPicture getPicture, Press press)
        : groups(groups), groupNum(N), getName(getName), getPicture(getPicture), press(press)
    {
        static_assert(N <= CATALOG_GROUP_MAX, "too many groups");
    }
    // the archive of the game with the textures of the pictures
    constexpr Catalog File(const char* path) const
    {
        Catalog catalog = *this;
        catalog.file = path;
        return catalog;
    }
    // The player can mark things with a star; they have a page of their own, the first one. They are saved by their numbers on the
    // SD card, so a number has to stay with its thing in later versions.
    constexpr Catalog Favorites() const
    {
        Catalog catalog = *this;
        catalog.hasFavorites = true;
        return catalog;
    }
    // num: the drawings have the numbers below it. version: raise it when a picture looks different than before, else the
    // players keep the old one of their SD card. end: called when nothing is drawn for a while, also in the middle of a
    // drawing: gives back what draw has allocated.
    constexpr Catalog Drawings(Draw draw, s32 num, u32 version, void (*end)() = NULL) const
    {
        Catalog catalog = *this;
        catalog.draw = draw;
        catalog.drawingNum = num;
        catalog.drawingVersion = version;
        catalog.endDraw = end;
        return catalog;
    }
    // Drawings that can look different the next time: the num numbers after those of Drawings. They are not saved but drawn
    // whenever the window opens, all of them at once, so draw has to be done with one call.
    constexpr Catalog ChangingDrawings(s32 num) const
    {
        Catalog catalog = *this;
        catalog.changingNum = num;
        return catalog;
    }
    // a button opens the window for building
    constexpr Catalog Builder(const CatalogBuilder* catalogBuilder) const
    {
        Catalog catalog = *this;
        catalog.builder = catalogBuilder;
        return catalog;
    }

    const CatalogGroup* groups;
    s32 groupNum;
    GetName getName;
    GetPicture getPicture;
    Press press;
    const char* file = NULL;
    const CatalogBuilder* builder = NULL;
    Draw draw = NULL;
    bool hasFavorites = false;
    s32 drawingNum = 0; // (with changingNum up to DRAWING_MAX)
    s32 changingNum = 0;
    u32 drawingVersion = 0;
    void (*endDraw)() = NULL;
};

// an entry whose press opens the catalog
constexpr Entry OpenCatalog(const char* label, const Catalog* catalog)
{
    Entry entry = detail::MakeEntry(Entry::KIND_CATALOG, label);
    entry.catalog = catalog;
    return entry;
}
} // namespace leaf
