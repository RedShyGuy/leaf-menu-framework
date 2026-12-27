#pragma once

#include "types.h"
#include "nw/lyt/lyt_Types.h"
#include "script/dRenderRubySet.h"

namespace leaf {
namespace menu {
// A text of several lines. One that does not fit is made narrower, then its lines are broken again and it is cut ("...").
// In Japan the words can have their reading above them (ruby), with the measures of the bubble of the game
// (cmn_dialog_A.bclyt); then there is room for one line less.
class LeafMenuParagraph : public script::RenderRubySet
{
public:
    explicit LeafMenuParagraph(u32 length); // at most LENGTH - 1 letters

    // rubyBox: the place of the readings, a child of the text box
    void Setup(nw::lyt::TextBox* textBox, nw::lyt::TextBox* rubyBox, f32 width, s32 lineMax);
    // (before Set)
    void SetLineMax(s32 lineMax) { m_LineMax = lineMax; }
    void Set(const char* file, const char* label);
    // word: with its rubies (ReadTextWithRuby), at most READ_LENGTH - 1 letters; it is changed
    void SetWord(script::IWord* word);

    static const u32 READ_LENGTH = 401;

private:
    static const u32 LENGTH = 200; // (with the end)

    // breaks a text into lines (into out, with its end; the old line feeds are gone); returns its length
    s32 Break(char16* text, s32 lineMax, char16 (&out)[LENGTH]) const;

    f32 m_Width;
    s32 m_LineMax;
    f32 m_LineSpace; // without rubies
    nw::lyt::Size m_FontSize;
};
} // namespace menu
} // namespace leaf
