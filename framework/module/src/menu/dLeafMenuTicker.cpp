#include "menu/dLeafMenuTicker.h"

#include "nw/lyt/lyt_TextBox.h"
#include "script/dChip.h"
#include "script/dWordCPtr.h"
#include "script/dWordFix.h"

namespace leaf {
namespace menu {
namespace {
// (as Chip::CalcFitScale)
const f32 FIT_SPACE = 1.0f;
// The game breaks a line that is wider than its text box, so the box is wider than every name. The place of the name is
// only m_Width.
const f32 BOX_WIDTH = 1000.0f;
const char16 CUT_CHAR = '.';
const s32 CUT_LENGTH = 3;
// per frame
const f32 SPEED = 1.0f;
const s32 WAIT_FRAMES_BEGIN = 25;
const s32 WAIT_FRAMES_END = 40;
// how far a letter moves out of its place at the left (the round end of the line has room for it)
const f32 LEFT_SPACE = 6.0f;
} // namespace

LeafMenuTicker::LeafMenuTicker(u32 length)
    : LeafMenuLabel(length), m_pFile(NULL), m_pLabel(NULL), m_X(0.0f), m_Width(0.0f), m_Length(0), m_Begin(0), m_End(0),
      m_CutWidth(0.0f), m_Offset(0.0f), m_Wait(0), m_IsLong(false), m_IsActive(false)
{
}

void LeafMenuTicker::Set(const char* file, const char* label, f32 x, f32 width)
{
    // (it runs on when only the value of the entry has changed)
    if (file == m_pFile && label == m_pLabel && x == m_X && width == m_Width) {
        return;
    }
    m_pFile = file;
    m_pLabel = label;
    m_X = x;
    m_Width = width;
    m_IsActive = false;
    m_pTextBox->m_Size.width = BOX_WIDTH;
    m_pTextBox->SetTranslate(nn::math::VEC3(m_X, m_pTextBox->m_Translate.y, 0.0f));

    script::WordFix<LENGTH> word;
    ReadText(&word, file, label);
    m_pTextBox->SetFontSize(m_FontSize);
    m_Length = word.GetLength();
    std::memcpy(m_Name, word.m_Buffer, sizeof(m_Name));
    const char16* begin = m_Name;
    const char16* nameEnd = m_Name + m_Length;
    const f32 length = script::Chip::MeasureWidth(m_pTextBox, &begin, &nameEnd) + FIT_SPACE;
    f32 scale = length > width ? width / length : 1.0f;
    const f32 scaleMin = GetFitScaleMin(m_FontSize);
    m_IsLong = scale < scaleMin || m_Length > GetShownMax();
    if (scale < scaleMin) {
        scale = scaleMin;
    }
    m_pTextBox->SetFontSize(nw::lyt::Size(m_FontSize.width * scale, m_FontSize.height));
    if (!m_IsLong) {
        SetText(&word);
        CommitText();
        return;
    }
    m_Starts[0] = 0.0f;
    for (s32 i = 1; i <= m_Length; i++) {
        const char16* end = m_Name + i;
        m_Starts[i] = script::Chip::MeasureWidth(m_pTextBox, &begin, &end);
    }
    const char16 cut[] = {CUT_CHAR, CUT_CHAR, CUT_CHAR};
    begin = cut;
    const char16* cutEnd = cut + CUT_LENGTH;
    m_CutWidth = script::Chip::MeasureWidth(m_pTextBox, &begin, &cutEnd);
    ShowCut();
}

bool LeafMenuTicker::Update(bool isActive)
{
    if (!m_IsLong || (!isActive && !m_IsActive)) {
        return false;
    }
    if (isActive != m_IsActive) {
        m_IsActive = isActive;
        m_Offset = 0.0f;
        m_Wait = WAIT_FRAMES_BEGIN;
        ShowCut();
        return true;
    }
    if (m_Wait > 0) {
        m_Wait--;
        return false;
    }
    const f32 offsetMax = m_Starts[m_Length] - m_Width;
    if (m_Offset >= offsetMax) {
        // from the start again
        m_Offset = 0.0f;
        m_Wait = WAIT_FRAMES_BEGIN;
        ShowCut();
        return true;
    }
    m_Offset += SPEED;
    if (m_Offset >= offsetMax) {
        m_Offset = offsetMax;
        m_Wait = WAIT_FRAMES_END;
    }
    ShowPart();
    return true;
}

void LeafMenuTicker::ShowCut()
{
    const f32 width = m_Width - m_CutWidth;
    s32 end = 0;
    while (end < m_Length && end < GetShownMax() - CUT_LENGTH && m_Starts[end + 1] <= width) {
        end++;
    }
    while (end > 0 && m_Name[end - 1] == ' ') {
        end--;
    }
    m_pTextBox->SetTranslate(nn::math::VEC3(m_X, m_pTextBox->m_Translate.y, 0.0f));
    SetPart(0, end, true);
}

void LeafMenuTicker::ShowPart()
{
    s32 begin = 0;
    while (begin < m_Length && m_Starts[begin] < m_Offset - LEFT_SPACE) {
        begin++;
    }
    // (half a dot more: the numbers are not exact)
    f32 right = m_Offset + m_Width + 0.5f;
    s32 shownMax = GetShownMax();
    const bool isCut = m_Starts[m_Length] > right || m_Length - begin > shownMax;
    if (isCut) {
        right -= m_CutWidth;
        shownMax -= CUT_LENGTH;
    }
    s32 end = begin;
    while (end < m_Length && end - begin < shownMax && m_Starts[end + 1] <= right) {
        end++;
    }
    m_pTextBox->SetTranslate(nn::math::VEC3(m_X + m_Starts[begin] - m_Offset, m_pTextBox->m_Translate.y, 0.0f));
    if (begin != m_Begin || end != m_End) {
        SetPart(begin, end, isCut);
    }
}

void LeafMenuTicker::SetPart(s32 begin, s32 end, bool isCut)
{
    char16 text[LENGTH + CUT_LENGTH];
    s32 length = 0;
    for (s32 i = begin; i < end; i++) {
        text[length++] = m_Name[i];
    }
    for (s32 i = 0; isCut && i < CUT_LENGTH; i++) {
        text[length++] = CUT_CHAR;
    }
    text[length] = 0;
    const script::WordCPtr word(text, length + 1);
    SetText(&word);
    CommitText();
    m_Begin = begin;
    m_End = end;
}
} // namespace menu
} // namespace leaf
