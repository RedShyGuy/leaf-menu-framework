#pragma once

#include "types.h"
#include "nn/math/math_Vector2.h"
#include "nw/font/font_TagProcessorBase.h"
#include "script/dRenderBase.h"

namespace nw::ut {
struct Rect;
} // namespace nw::ut

namespace script {
// The renderer of the main text: tags for the font scale, colors and the cursor, and the positions and widths of the
class RenderMain : public ::script::RenderBase
{
public:
    struct Store;

    RenderMain(u32 textLength, u32 storeNum, u32 tagNum);
    virtual ~RenderMain();
    virtual Operation Process(u16 code, Context* ctx);
    virtual Operation CalcRect(nw::ut::Rect* pRect, u16 code, Context* ctx);
    u32 m_Offset;                 // 0x2C the next ruby base
    Store* m_pStore;              // 0x30
    u32 m_Size;                   // 0x34 the number of ruby bases
    u8 m_IsEndAtLineFeed;         // 0x38 a line feed ends the drawing
    nn::math::VEC2 m_SavedScale;  // 0x3C the scale of the writer during a line feed (none: -1)
};
ASSERT_SIZE(RenderMain, 0x44);
} // namespace script
