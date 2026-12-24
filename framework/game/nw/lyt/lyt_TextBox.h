#pragma once

#include "types.h"
#include "nw/lyt/lyt_Pane.h"
#include "nw/lyt/lyt_Types.h"
#include "nw/ut/ut_Color8.h"

namespace nw::font {
class Font;
struct DispStringBuffer;
template <typename T> class TagProcessorBase;
} // namespace nw::font

namespace nw::lyt {
class Material;

// A pane that draws a string with a font: with GL through a TextWriter, or with GPU commands
// from a display string buffer (Drawer).
class TextBox : public ::nw::lyt::Pane
{
public:
    TextBox() = delete; // (the class is larger, only what is used is here)
    typedef font::TagProcessorBase<wchar_t> TagProcessor;
    void SetLineSpace(f32 lineSpace)
    {
        const bool isChanged = m_LineSpace != lineSpace;
        m_IsTextChanged |= isChanged;
        if (isChanged) {
            m_LineSpace = lineSpace;
        }
    }
    void SetFontSize(const Size& fontSize)
    {
        const bool isChanged = !(m_FontSize.width == fontSize.width && m_FontSize.height == fontSize.height);
        m_IsTextChanged |= isChanged;
        if (isChanged) {
            m_FontSize = fontSize;
        }
    }

    wchar_t* m_TextBuf;                         // 0x0D4
    ut::Color8 m_TextColors[2];                 // 0x0D8 top, bottom
    const font::Font* m_pFont;                  // 0x0E0
    Size m_FontSize;                            // 0x0E4
    f32 m_LineSpace;                            // 0x0EC
    f32 m_CharSpace;                            // 0x0F0
    TagProcessor* m_pTagProcessor;              // 0x0F4
    u16 m_TextBufBytes;                         // 0x0F8
    u16 m_TextLen;                              // 0x0FA
    u8 m_TextPosition;                          // 0x0FC
    u8 m_TextAlignment;                         // 0x0FD 0: by m_TextPosition, 1: left, 2: center, 3: right
    bool m_IsTextChanged;                       // 0x0FE the display string buffer is old
    Material* m_pMaterial;                      // 0x100
    font::DispStringBuffer* m_pDispStringBuf;   // 0x104
};
} // namespace nw::lyt
