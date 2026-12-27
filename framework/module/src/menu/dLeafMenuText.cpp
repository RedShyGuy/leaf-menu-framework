#include "menu/dLeafMenuText.h"

#include "dDiagnose.h"
#include "menu/dLeafMenuTag.h"
#include "nw/lyt/lyt_TextBox.h"
#include "Other/dRegion.h"
#include "script/dChip.h"
#include "script/dNumberFormat.h"
#include "script/dUiMgr.h"
#include "script/dWordCPtr.h"
#include "script/dWordFix.h"

namespace leaf {
namespace menu {
namespace {
const u32 LABEL_LENGTH = 41;
const u32 NUMBER_LENGTH = 20;
// (the digits of NUMBER_MAX and one for the format)
const s32 NUMBER_WIDTH = 10;
const f32 LETTER_WIDTH_MIN = 12.24f; // (80 % of the names in the lines)
const f32 FIT_SCALE_MIN = 0.7f;
const char16 CUT_CHAR = '.';
const u32 CUT_LENGTH = 3;

// Chip::CalcFitScale of the game also measures what is behind the end of a text, e.g. the letters before it was cut.
f32 CalcFitScale(const nw::lyt::TextBox* textBox, const script::IWord& word)
{
    const char16* begin = word.GetWord();
    const char16* end = begin + word.GetLength();
    const f32 width = script::Chip::MeasureWidth(textBox, &begin, &end) + 1.0f;
    return width > textBox->m_Size.width ? textBox->m_Size.width / width : 1.0f;
}

// (with the separators of the region, as the window of the Bells)
void FormatNumber(script::IWord* word, s32 value)
{
    script::NumberFormat format;
    format.Format(word, value, NUMBER_WIDTH, script::NumberFormat::PAD_BY_REGION,
                  script::NumberFormat::SEPARATOR_BY_REGION);
}
} // namespace

bool IsRubyRegion()
{
    return GetRegionIndex() == REGION_INDEX_JAPAN;
}

void ReadTextWithRuby(script::IWord* word, const char* file, const char* label)
{
    script::UiMgr* uiMgr = script::UiMgr::s_pInstance;
    uiMgr->Begin(NULL);
    uiMgr->ReadWordByLabel(word, file, label, 0);
    uiMgr->End();
}

void ReadText(script::IWord* word, const char* file, const char* label)
{
    ReadTextWithRuby(word, file, label);
    tag::Remove(word->GetWord());
}

f32 GetFitScaleMin(const nw::lyt::Size& fontSize)
{
    const f32 scale = LETTER_WIDTH_MIN / fontSize.width;
    return scale < FIT_SCALE_MIN ? FIT_SCALE_MIN : scale;
}

void FitLine(nw::lyt::TextBox* textBox, const nw::lyt::Size& fontSize, u32 lengthMax, script::IWord* word)
{
    textBox->SetFontSize(fontSize);
    const f32 scaleMin = GetFitScaleMin(fontSize);
    f32 scale = CalcFitScale(textBox, *word);
    if (scale >= scaleMin && word->GetLength() <= lengthMax) {
        textBox->SetFontSize(nw::lyt::Size(fontSize.width * scale, fontSize.height));
        return;
    }
    textBox->SetFontSize(nw::lyt::Size(fontSize.width * scaleMin, fontSize.height));
    char16* text = word->GetWord();
    u32 length = word->GetLength();
    if (length > lengthMax) {
        length = lengthMax;
    }
    // (the dots replace letters, so the word has room for them)
    do {
        length--;
        for (u32 i = 0; i < CUT_LENGTH && i <= length; i++) {
            text[length - i] = CUT_CHAR;
        }
        text[length + 1] = 0;
    } while (length > CUT_LENGTH && CalcFitScale(textBox, *word) < 1.0f);
}

void SetupTextBox(script::RenderGarden* render, nw::lyt::TextBox* textBox)
{
    render->SetTextBoxes(textBox, NULL);
    if (textBox->m_pDispStringBuf == NULL) {
        Diagnose(DIAGNOSE_MEMORY);
    }
}

void LeafMenuLabel::Setup(nw::lyt::TextBox* textBox)
{
    SetupTextBox(this, textBox);
    m_FontSize = textBox->m_FontSize;
}

void LeafMenuLabel::SetWord(const script::IWord& word)
{
    m_pTextBox->SetFontSize(m_FontSize);
    const f32 scale = CalcFitScale(m_pTextBox, word);
    m_pTextBox->SetFontSize(nw::lyt::Size(m_FontSize.width * scale, m_FontSize.height));
    SetText(&word);
    CommitText();
}

void LeafMenuLabel::SetLongWord(script::IWord* word)
{
    FitLine(m_pTextBox, m_FontSize, m_Main.m_Len, word);
    SetText(word);
    CommitText();
}

void LeafMenuLabel::Set(const char* file, const char* label)
{
    script::WordFix<LABEL_LENGTH> word;
    ReadText(&word, file, label);
    SetWord(word);
}

void LeafMenuLabel::SetSymbol(Symbol symbol)
{
    script::WordFix<2> word;
    word.GetWord()[0] = symbol;
    word.GetWord()[1] = 0;
    SetWord(word);
}

void LeafMenuLabel::SetNumber(s32 value)
{
    script::WordFix<NUMBER_LENGTH> word;
    FormatNumber(&word, value);
    SetWord(word);
}

void LeafMenuLabel::SetNumber(const char* file, const char* label, s32 value)
{
    const char16 space[] = {' ', 0};
    script::WordFix<LABEL_LENGTH> word;
    ReadText(&word, file, label);
    word.Append(script::WordCPtr(space, 2));
    script::WordFix<NUMBER_LENGTH> number;
    FormatNumber(&number, value);
    word.Append(number);
    SetWord(word);
}
} // namespace menu
} // namespace leaf
