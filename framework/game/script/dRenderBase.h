#pragma once

#include "types.h"
#include "nn/math/math_Vector2.h"
#include "nw/font/font_TagProcessorBase.h"
#include "nw/ut/ut_Color8.h"

namespace nw::font {
template <typename T> struct PrintContext;
} // namespace nw::font

namespace script {
// The text of a text box with the processor of its tags: the text buffer (written by RenderTrace), positions in it and
// them.
class RenderBase : public ::nw::font::TagProcessorBase<wchar_t>
{
public:
    typedef nw::font::PrintContext<wchar_t> Context;

    // a position in the text; the first one is where the text is written
    struct Position
    {
        Position() : pText(NULL) {}
        ~Position() {}

        char16* pText; // 0x0
    };

    RenderBase(u32 length, u32 tagNum);
    virtual ~RenderBase();

    // (inline) the length of the written text, at most the size of the buffer
    u32 GetTextLength() const
    {
        s32 length = m_pBuf[m_Count - 1].pText - m_pText;
        if (length < 0) {
            return 0;
        }
        if (m_Len < static_cast<u32>(length)) {
            return m_Len;
        }
        return length;
    }
    nw::ut::Color8 m_TextColors[2]; // 0x04 the default colors (top, bottom)
    nn::math::VEC2 m_FontSize;      // 0x0C the scale of the font for the size of the text box (none: -1)
    char16* m_pText;                // 0x14
    u32 m_Len;                      // 0x18 the size of the text buffer in characters
    u32 m_Count;                    // 0x1C the number of positions
    Position* m_pBuf;               // 0x20
    u8* m_pBuf2;                    // 0x24 a flag per position (set: something was written)
    char16* m_pEnd;                 // 0x28 the end of the text buffer
};
ASSERT_SIZE(RenderBase, 0x2C);
} // namespace script
