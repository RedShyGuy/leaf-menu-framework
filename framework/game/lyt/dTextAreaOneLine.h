#pragma once

#include "types.h"
#include "lyt/dTextArea.h"

namespace nn::math {
struct VEC2;
} // namespace nn::math

namespace sead {
class Heap;
} // namespace sead

namespace ssys::ma::lyt {
class ArcResAccReader;
} // namespace ssys::ma::lyt

namespace lyt {
// A TextArea of one line (no guide text and base lines; the text box is 16 wider than the line). The derived classes
// only name their layout.
class TextAreaOneLine : public ::lyt::TextArea
{
public:
    TextAreaOneLine(u32 unknown, s32 priority, sead::Heap* heap);
    virtual ~TextAreaOneLine();
    void Calc(bool isAnimate);
    void Setup(ssys::ma::lyt::ArcResAccReader* arcReader, ssys::ma::lyt::ArcResAccReader* decorArcReader);
    bool GetIndexAtPosition(s32* index, const nn::math::VEC2* pos);
    const char* GetLayoutName() { return ""; }
    s32 GetDecorNum() { return 1; }
    s32 GetLineNum() { return 1; }
    s32 GetScrollLineNum() { return 1; }
    s32 GetLineOffset() { return 0; }
};
} // namespace lyt
