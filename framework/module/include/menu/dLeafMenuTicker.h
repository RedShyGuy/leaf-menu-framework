#pragma once

#include "types.h"
#include "menu/dLeafMenuText.h"

namespace leaf {
namespace menu {
// A name of any length: that of an entry or a title. One that is a little too long is made narrower. When that is not enough, it is cut too
// ("A long na...") and runs through its place while its entry is selected; the "..." stays until its end is seen. It always stays in one line.
class LeafMenuTicker : public LeafMenuLabel
{
public:
    explicit LeafMenuTicker(u32 length); // the letters that can be seen at once

    // x, width: the place for the name (x: its left end, for a centered text box its middle)
    void Set(const char* file, const char* label, f32 x, f32 width);
    // called in every frame; true: the text has moved
    bool Update(bool isActive);

private:
    static const u32 LENGTH = 81; // (with the end)

    s32 GetShownMax() const { return m_Main.m_Len; }
    void ShowCut();
    // the letters that fit when the name has moved by m_Offset
    void ShowPart();
    void SetPart(s32 begin, s32 end, bool isCut);

    const char* m_pFile;
    const char* m_pLabel;
    f32 m_X;
    f32 m_Width;
    char16 m_Name[LENGTH];
    f32 m_Starts[LENGTH]; // where each letter starts, the last one: the width of the name
    s32 m_Length;
    s32 m_Begin; // the letters that are shown
    s32 m_End;
    f32 m_CutWidth; // of the "..."
    f32 m_Offset;
    s32 m_Wait; // the frames until it moves on
    bool m_IsLong;
    bool m_IsActive;
};
} // namespace menu
} // namespace leaf
