#pragma once

#include "types.h"

namespace nw::ut {
// An RGBA color with 8 bits per channel. Member.
class Color8
{
public:
    // white
    Color8() : r(0xFF), g(0xFF), b(0xFF), a(0xFF) {}
    Color8(u8 red, u8 green, u8 blue, u8 alpha) : r(red), g(green), b(blue), a(alpha) {}
    // (nw::lyt::Pane::SetVtxColor / GetVtxColor), which it does for classes with a copy constructor
    // or a destructor of their own; copies of classes with colors are still block copies
    // (memcpy of the TextWriter in TextWriterBase::Print), so it is the destructor
    ~Color8() {}

    u8 r; // 0x0
    u8 g; // 0x1
    u8 b; // 0x2
    u8 a; // 0x3
};
ASSERT_SIZE(Color8, 0x4);
} // namespace nw::ut
