#pragma once

#include "types.h"
#include "script/dRenderMain.h"

namespace nw::lyt {
class TextBox;
} // namespace nw::lyt

namespace script {
class IWord;

// The renderer of a message with rubies in up to two pairs of text boxes (main text, ruby text), no virtual functions.
class RenderRubySet
{
public:
    // length: the characters of both texts; storeNum: the rubies of the main text
    RenderRubySet(u32 length, u32 storeNum);
    ~RenderRubySet();

    void SetTextBoxes(nw::lyt::TextBox* pText, nw::lyt::TextBox* pTextRuby, nw::lyt::TextBox* pText2,
                      nw::lyt::TextBox* pText2Ruby);
    void SetText(const IWord* word);
    // the text buffers into the text boxes
    void CommitText();

    RenderMain m_Main;                  // 0x00
    alignas(4) u8 m_Ruby[0x34];                  // 0x44, RenderRuby
    alignas(4) u8 m_Trace[0x74];                // 0x78, RenderTrace
    nw::lyt::TextBox* m_pText;          // 0xEC
    nw::lyt::TextBox* m_pTextRuby;      // 0xF0
    nw::lyt::TextBox* m_pText2;         // 0xF4
    nw::lyt::TextBox* m_pText2Ruby;     // 0xF8
    bool m_IsTextBoxSet;                // 0xFC
};
ASSERT_SIZE(RenderRubySet, 0x100);
} // namespace script
