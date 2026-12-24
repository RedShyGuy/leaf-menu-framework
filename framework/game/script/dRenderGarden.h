#pragma once

#include "types.h"
#include "script/dChip.h"
#include "script/dRenderBase.h"
#include "script/dRenderMain.h"

namespace nw::lyt {
class TextBox;
} // namespace nw::lyt

namespace script {
class IWord;

class RenderGarden
{
public:
    RenderGarden(u32 length = 2);
    ~RenderGarden();

    void SetTextBoxes(nw::lyt::TextBox* pTextBox, nw::lyt::TextBox* pTextBox2);
    void SetText(const IWord* word);
    // the text buffer into the text boxes
    void CommitText();
    // (inline) the width of the written text in the text box
    f32 MeasureWidth() const
    {
        const char16* begin = m_Main.m_pText;
        const char16* end = m_Main.m_pBuf[m_Main.m_Count - 1].pText;
        return Chip::MeasureWidth(m_pTextBox, &begin, &end);
    }

    RenderMain m_Main;             // 0x00
    alignas(4) u8 m_Trace[0x74];           // 0x44, RenderTrace
    nw::lyt::TextBox* m_pTextBox;  // 0xB8
    nw::lyt::TextBox* m_pTextBox2; // 0xBC
    bool m_IsTextBoxSet;           // 0xC0
};
ASSERT_SIZE(RenderGarden, 0xC4);
} // namespace script
