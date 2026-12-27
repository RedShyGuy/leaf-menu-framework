#pragma once

#include "types.h"
#include "nw/lyt/lyt_Types.h"
#include "script/dRenderGarden.h"

namespace leaf {
namespace menu {
// Japanese texts can have the reading above a word (ruby)
bool IsRubyRegion();
// the text of a label into the word (one line has no room for rubies: they are removed)
void ReadTextWithRuby(script::IWord* word, const char* file, const char* label);
void ReadText(script::IWord* word, const char* file, const char* label);

// Puts a text into its text box. The box gets 312 bytes of drawing commands for every letter it can hold, from the heap of
// the layouts, and when that is full the text is just missing. So every text has only the room it needs.
void SetupTextBox(script::RenderGarden* render, nw::lyt::TextBox* textBox);

// (with the separators of the region, as the window of the Bells)
void FormatNumber(script::IWord* word, s32 value);

// letters of the font of the game that are pictures
enum Symbol : char16
{
    SYMBOL_KEY_A = 0xE000,
    SYMBOL_KEY_B = 0xE001,
    SYMBOL_KEY_X = 0xE002,
    SYMBOL_KEY_Y = 0xE003,
    SYMBOL_KEY_L = 0xE004,
    SYMBOL_KEY_R = 0xE005,
    SYMBOL_STAR = 0xE030,
};

// A text of one line that is made narrower when it does not fit (as script::RenderGardenFit, which always has 41 letters).
class LeafMenuLabel : public script::RenderGarden
{
public:
    explicit LeafMenuLabel(u32 length) : script::RenderGarden(length), m_FontSize(0.0f, 0.0f) {}

    void Setup(nw::lyt::TextBox* textBox);
    void Set(const char* file, const char* label);
    void SetNumber(s32 value);
    void SetSymbol(Symbol symbol);
    // a text and the number behind it
    void SetNumber(const char* file, const char* label, s32 value);
    void SetWord(const script::IWord& word);
    // what the player has typed can be so long that it has to be cut (FitLine changes the word)
    void SetLongWord(script::IWord* word);
    // the width of the text that is shown
    f32 GetWidth() const { return m_Main.GetTextLength() > 0 ? MeasureWidth() : 0.0f; }

protected:
    nw::lyt::Size m_FontSize; // that of the text box, without scaling
};

// Makes one line fit into the width of its text box: narrower letters (from fontSize on), and when that is not enough it is
// cut ("..."). lengthMax: the letters the text box can hold.
void FitLine(nw::lyt::TextBox* textBox, const nw::lyt::Size& fontSize, u32 lengthMax, script::IWord* word);
// how much narrower the letters of a text box may get: not so narrow that they are hard to read, and large ones not so much
// that they look squeezed
f32 GetFitScaleMin(const nw::lyt::Size& fontSize);

// a text T with room for LENGTH letters
template <class T, u32 LENGTH>
class LeafMenuSized : public T
{
public:
    LeafMenuSized() : T(LENGTH) {}
};
} // namespace menu
} // namespace leaf
