#pragma once

#include "types.h"
#include "leaf/dEntry.h"

namespace leaf {
// A window for painting the ground of a place, e.g. its grass: the player moves a square there and paints with one of a few
// values, each with a color and a name. The upper screen shows the place.
//
//     constexpr leaf::PaintValue VALUES[] = {{"Dry", 0xD3AB78, 0xC29762}, {"Wet", 0x8D7048, 0x7A5E3A}};
//     constexpr leaf::Painter SAND = leaf::Painter(VALUES, Check, Begin, End, Update, Move, Paint, Pick);
//     ... leaf::OpenPainter("Sand", &SAND)
//
// What a value means, only the project knows: the framework hands its index back.

const s32 PAINT_VALUE_MAX = 5;
const s32 PAINT_NONE = -1;

struct PaintValue
{
    const char* label; // its name
    u32 top;           // the colors of its button (0xRRGGBB)
    u32 bottom;
};

struct Painter
{
    static const s32 SIZE_LARGEST = 5;

    // why painting does not work here (NULL: it works)
    typedef Message (*Check)();
    // in every frame while the window is open: shows the square. size: its units in both directions (1, 3 or 5)
    typedef void (*Update)(s32 size);
    // moves the square, x to the right and z to the front (-1 to 1); false: it is at the edge
    typedef bool (*Move)(s32 x, s32 z);
    // paints the units of the square; false: nothing can be painted there
    typedef bool (*Paint)(s32 value, s32 size);
    // the value in the middle of the square (PAINT_NONE: nothing can be painted there)
    typedef s32 (*Pick)();

    // begin, end: the window opens and closes (end: also when the place ends)
    template <u32 N>
    constexpr Painter(const PaintValue (&values)[N], Check check, void (*begin)(), void (*end)(), Update update, Move move,
                      Paint paint, Pick pick)
        : values(values), valueNum(N), check(check), begin(begin), end(end), update(update), move(move), paint(paint), pick(pick)
    {
        static_assert(N <= PAINT_VALUE_MAX, "too many values");
    }
    // A button that paints everything with the value. label: its name; confirmLabel, yesLabel: the question before it, and the
    // button for yes (as Entry::Confirm: up to 3 lines, the window adds that it cannot be undone)
    constexpr Painter Fill(const char* label, const char* confirmLabel, const char* yesLabel, void (*function)(s32 value)) const
    {
        Painter painter = *this;
        painter.fillLabel = label;
        painter.fillConfirmLabel = confirmLabel;
        painter.fillYesLabel = yesLabel;
        painter.fill = function;
        return painter;
    }

    const PaintValue* values;
    s32 valueNum;
    Check check;
    void (*begin)();
    void (*end)();
    Update update;
    Move move;
    Paint paint;
    Pick pick;
    const char* fillLabel = NULL;
    const char* fillConfirmLabel = NULL;
    const char* fillYesLabel = NULL;
    void (*fill)(s32 value) = NULL;
};

// an entry whose press opens the window (its title is the label)
constexpr Entry OpenPainter(const char* label, const Painter* painter)
{
    Entry entry = detail::MakeEntry(Entry::KIND_PAINTER, label);
    entry.painter = painter;
    return entry;
}
} // namespace leaf
