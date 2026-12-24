#pragma once

#include "types.h"
#include "lyt/dObject.h"
#include "nw/ut/ut_Color8.h"

namespace lyt {
class AnmObject;
} // namespace lyt

namespace nn::math {
struct VEC2;
} // namespace nn::math

namespace nw::lyt {
class Group;
class Pane;
class TextBox;
} // namespace nw::lyt

namespace sead {
class Heap;
} // namespace sead

namespace ssys::ma::lyt {
class ArcResAccReader;
} // namespace ssys::ma::lyt

namespace lyt {
// The text being typed on the software keyboard (sys::TextManager): the layout "<GetLayoutName()>.bclyt" with the
// text box T_textArea (and T_textArea_guide, shown while the text is empty), the lines P_baseLine_NN, a blinking
// cursor (DecorCursor.bclyt) and highlights (DecorArea_*.bclyt) for the romaji being composed, the selection and the
// multi-tap key, attached to the pane N_decor. The text of the visible lines is rebuilt each frame with color tags
// and the line feed symbol.
class TextArea : public ::lyt::Object
{
public:
    // the drawn text, with the tags
    static const s32 DRAW_BUFFER_LENGTH = 0x201;

    TextArea(u32 unknown, s32 priority, sead::Heap* heap);
    virtual ~TextArea();
    // the text, the cursor and the highlights of the visible lines
    void Calc(bool isAnimate);
    virtual void Setup(ssys::ma::lyt::ArcResAccReader* arcReader, ssys::ma::lyt::ArcResAccReader* decorArcReader);
    // the index of the character at the position of the lower screen; true if it is behind the end of its line
    virtual bool GetIndexAtPosition(s32* index, const nn::math::VEC2* pos);
    virtual void vf_0x18();
    virtual const char* GetLayoutName() { return "TextArea_01"; }
    // the decorations of each kind (one per line)
    virtual s32 GetDecorNum() { return 4; }
    // the lines of the text box
    virtual s32 GetLineNum() { return 4; }
    // the lines the cursor stays within when it scrolls
    virtual s32 GetScrollLineNum() { return 2; }
    // the lines shown above the first scrolled line
    virtual s32 GetLineOffset() { return 1; }
    // the decoration objects, attached to the pane
    virtual void CreateDecor(ssys::ma::lyt::ArcResAccReader* arcReader, const char* paneName);
    // the drawn text into the text box
    virtual void ApplyText(u16 length);

    nw::lyt::TextBox* m_pTextBox;                  // 0x1B0 T_textArea
    nw::lyt::TextBox* m_pGuideTextBox;             // 0x1B4 T_textArea_guide
    Object* m_pCursor;                             // 0x1B8 DecorCursor
    AnmObject* m_pCursorAnim;                      // 0x1BC DecorCursor_blink
    nw::lyt::Pane* m_pCursorPane;                  // 0x1C0 N_decorCursor
    nw::lyt::Pane* m_pCursorMSPane;                // 0x1C4 P_decorCursorMS
    f32 m_LineTop;                                 // 0x1C8 the y of the first line
    Object* m_pRomanDecors[4];                     // 0x1CC DecorArea_roman (the romaji being composed)
    nw::lyt::Pane* m_pRomanDecorPanes[4];          // 0x1DC
    Object* m_pSelectDecors[4];                    // 0x1EC DecorArea_select (the selection)
    nw::lyt::Pane* m_pSelectDecorPanes[4];         // 0x1FC
    Object* m_pCellPhoneDecor;                     // 0x20C DecorArea_cellphone (the multi-tap key)
    nw::lyt::Pane* m_pCellPhoneDecorPane;          // 0x210
    wchar_t m_DrawBuffer[DRAW_BUFFER_LENGTH];      // 0x214
    s32 m_TopLine;                                 // 0x618
    s32 m_LastCursor;                              // 0x61C
    u32 m_ObjectUnknown;                           // 0x620 (passed to the decorations as Object::m_Unknown0x17C)
    bool m_IsMasked;                               // 0x624 the characters have the fixed width (a password)
    bool m_IsLineEnd;                              // 0x625
    alignas(4) u8 m_Writer[0x64];    // 0x628 measures the characters, nw::font::TextWriterBase<wchar_t>
    alignas(4) u8 m_TagProcessor[0x4];           // 0x68C of the text box, TextAreaTagProcessor
    alignas(4) u8 m_InvMtx[0x40];                      // 0x690 from the lower screen into the text box, nn::math::MTX44
    nw::ut::Color8 m_TextColor;                    // 0x6D0
    nw::lyt::Pane* m_pBaseLines[8];                // 0x6D4 P_baseLine_NN (two per line)
    nw::lyt::Group* m_pTextAreaGroup;              // 0x6F4 (set by TextAreaOneLineComTitle: G_textArea_N of its box)
};
ASSERT_SIZE(TextArea, 0x6F8);
} // namespace lyt
