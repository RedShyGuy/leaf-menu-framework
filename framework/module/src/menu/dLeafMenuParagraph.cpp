#include "menu/dLeafMenuParagraph.h"

#include "dDiagnose.h"
#include "menu/dLeafMenuTag.h"
#include "menu/dLeafMenuText.h"
#include "nw/lyt/lyt_TextBox.h"
#include "script/dChip.h"
#include "script/dWordCPtr.h"
#include "script/dWordFix.h"

namespace leaf {
namespace menu {
namespace {
// (wider than every line: the game breaks a line that is wider than its text box, also inside a word)
const f32 BOX_WIDTH = 1000.0f;
// between lines with rubies
const f32 RUBY_LINE_SPACE = 6.0f;
// the most words with a ruby
const u32 RUBY_MAX = 24;
const char16 DOTS[] = {'.', '.', '.'};
const s32 DOTS_LENGTH = 3;
// more than fit into a line
const s32 LINE_LETTERS = 60;

const char16 IDEOGRAPHIC_FIRST = 0x3000;
const char16 KANJI_FIRST = 0x4E00;
const char16 HANGUL_FIRST = 0xAC00;
const char16 HANGUL_LAST = 0xD7A3;
// letters a Japanese line does not begin or end with
const char16 NO_BEGIN[] = L"、。，．・！？」』）ー～ぁぃぅぇぉっゃゅょァィゥェォッャュョ";
const char16 NO_END[] = L"「『（";

// A text box takes a lot of memory for every letter (SetupTextBox), and there are two with rubies. Japanese texts are shorter.
u32 GetRoom(u32 length)
{
    return IsRubyRegion() ? length * 2 / 3 : length;
}

f32 MeasureText(const nw::lyt::TextBox* textBox, const char16* begin, const char16* end)
{
    return script::Chip::MeasureWidth(textBox, &begin, &end);
}

bool Contains(const char16* letters, char16 letter)
{
    while (*letters != 0) {
        if (*letters++ == letter) {
            return true;
        }
    }
    return false;
}

// Japanese has no spaces between its words: a line can end behind nearly every letter
bool IsJapanese(char16 letter)
{
    return letter >= IDEOGRAPHIC_FIRST && (letter < HANGUL_FIRST || letter > HANGUL_LAST);
}

// whether a line can end before text
bool IsLineEnd(const char16* text)
{
    const char16 next = tag::IsTag(text) ? KANJI_FIRST : *text;
    if (next == 0 || next == ' ') {
        return true;
    }
    const char16 last = text[-1];
    return IsJapanese(last) && !Contains(NO_END, last) && !Contains(NO_BEGIN, next);
}

// the line feeds of a text become spaces, between Japanese letters nothing
void JoinLines(char16* text)
{
    char16* out = text;
    const char16* source = text;
    char16 last = 0;
    while (*source != 0) {
        const char16* next = tag::Next(source);
        if (*source == '\n') {
            if (!IsJapanese(last)) {
                *out++ = ' ';
            }
            source = next;
            continue;
        }
        while (source < next) {
            *out++ = *source++;
        }
        last = next[-1];
    }
    *out = 0;
}
} // namespace

LeafMenuParagraph::LeafMenuParagraph(u32 length)
    : script::RenderRubySet(GetRoom(length), RUBY_MAX), m_Width(0.0f), m_LineMax(0), m_LineSpace(0.0f),
      m_FontSize(0.0f, 0.0f) {}

void LeafMenuParagraph::Setup(nw::lyt::TextBox* textBox, nw::lyt::TextBox* rubyBox, f32 width, s32 lineMax)
{
    // (without rubies the second text box takes no memory)
    const bool isRuby = IsRubyRegion();
    SetTextBoxes(textBox, isRuby ? rubyBox : NULL, NULL, NULL);
    if (textBox->m_pDispStringBuf == NULL || (isRuby && rubyBox->m_pDispStringBuf == NULL)) {
        Diagnose(DIAGNOSE_MEMORY);
    }
    m_Width = width;
    m_LineMax = lineMax;
    m_LineSpace = textBox->m_LineSpace;
    m_FontSize = textBox->m_FontSize;
    textBox->m_Size.width = BOX_WIDTH;
    rubyBox->m_Size.width = BOX_WIDTH;
}

void LeafMenuParagraph::Set(const char* file, const char* label)
{
    script::WordFix<READ_LENGTH> word;
    ReadTextWithRuby(&word, file, label);
    SetWord(&word);
}

void LeafMenuParagraph::SetWord(script::IWord* word)
{
    nw::lyt::TextBox* textBox = m_pText;
    textBox->SetFontSize(m_FontSize);
    // the lines as they are written
    s32 lineNum = 0;
    f32 width = 1.0f;
    bool hasRuby = false;
    const char16* begin = word->GetWord();
    for (const char16* c = begin;; c = tag::Next(c)) {
        hasRuby |= tag::IsTag(c);
        if (*c != '\n' && *c != 0) {
            continue;
        }
        const f32 lineWidth = MeasureText(textBox, begin, c);
        width = lineWidth > width ? lineWidth : width;
        lineNum++;
        if (*c == 0) {
            break;
        }
        begin = c + 1;
    }
    textBox->SetLineSpace(hasRuby ? RUBY_LINE_SPACE : m_LineSpace);
    const s32 lineMax = hasRuby ? m_LineMax - 1 : m_LineMax;
    f32 scale = width > m_Width ? m_Width / width : 1.0f;
    const f32 scaleMin = GetFitScaleMin(m_FontSize);
    const bool isFitting =
        scale >= scaleMin && lineNum <= lineMax && static_cast<u32>(tag::GetLength(word->GetWord())) <= m_Main.m_Len;
    if (!isFitting) {
        scale = scaleMin;
    }
    textBox->SetFontSize(nw::lyt::Size(m_FontSize.width * scale, m_FontSize.height));
    if (isFitting) {
        SetText(word);
    } else {
        char16 text[LENGTH];
        const s32 length = Break(word->GetWord(), lineMax, text);
        const script::WordCPtr broken(text, length + 1);
        SetText(&broken);
    }
    CommitText();
}

s32 LeafMenuParagraph::Break(char16* text, s32 lineMax, char16 (&out)[LENGTH]) const
{
    // (of a text with several lines the game measures only the widest one)
    JoinLines(text);
    const f32 dotsWidth = MeasureText(m_pText, DOTS, DOTS + DOTS_LENGTH);
    s32 length = 0;
    for (s32 line = 0; line < lineMax && *text != 0; line++) {
        // (the text can also end before the last line, when the text box has no room for more letters)
        const s32 room = static_cast<s32>(m_Main.m_Len) - DOTS_LENGTH - length;
        const bool isLast = line == lineMax - 1 || (room < LINE_LETTERS && room <= tag::GetLength(text));
        const f32 width = isLast ? m_Width - dotsWidth : m_Width;
        // the last place in this line where it can end
        const char16* end = text;
        const char16* fit = NULL;
        while (*end != 0) {
            const char16* next = tag::Next(end);
            if (next - text >= room || MeasureText(m_pText, text, next) > width) {
                break;
            }
            end = next;
            if (IsLineEnd(end)) {
                fit = end;
            }
        }
        if (fit != NULL) {
            end = fit;
        } else if (end == text) {
            break;
        }
        if (line > 0) {
            out[length++] = '\n';
        }
        while (text < end) {
            out[length++] = *text++;
        }
        while (*text == ' ') {
            text++;
        }
    }
    for (s32 i = 0; *text != 0 && i < DOTS_LENGTH; i++) {
        out[length++] = DOTS[i];
    }
    out[length] = 0;
    return length;
}
} // namespace menu
} // namespace leaf
