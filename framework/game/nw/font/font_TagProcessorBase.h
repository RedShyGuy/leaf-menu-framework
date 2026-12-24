#pragma once

#include "types.h"

namespace nw::font {
template <typename T> struct PrintContext;
} // namespace nw::font

namespace nw::ut {
struct Rect;
} // namespace nw::ut

namespace nw::font {
// Handles the control characters (below ' ') of a string the text writer prints: the base version knows tab and line
// feed.
template <typename T>
class TagProcessorBase
{
public:
    // what the writer does after the control character
    enum Operation
    {
        OPERATION_DEFAULT,
        OPERATION_NO_CHAR_SPACE,  // no character space before the next character
        OPERATION_CHAR_SPACE,     // a character space before the next character
        OPERATION_NEXT_LINE,
        OPERATION_END_DRAW
    };
    TagProcessorBase() {}
    virtual ~TagProcessorBase(); // slot 0x00
    // the control character is processed
    virtual Operation Process(u16 code, PrintContext<T>* pContext); // slot 0x08
    // the control character is processed and its rectangle is calculated
    virtual Operation CalcRect(nw::ut::Rect* pRect, u16 code, PrintContext<T>* pContext); // slot 0x0C
};
} // namespace nw::font
