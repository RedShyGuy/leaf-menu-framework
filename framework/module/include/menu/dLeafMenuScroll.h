#pragma once

#include "types.h"
#include "List/dCommonScrollBar.h"

namespace leaf {
namespace menu {
// The scroll bar of the menu: the one of the lists of the game (CommonScrollBar), only for touch. The cursor keys belong
// to the buttons of the menu, which scroll when the cursor leaves the list.
class LeafMenuScroll
{
public:
    // rowNum: the lines that are shown
    explicit LeafMenuScroll(s32 rowNum) : m_Bar(NULL), m_RowNum(rowNum), m_IsReady(false) {}

    // parent: where the bar is shown, halfLength: of the bar without its arrows
    void Setup(nw::lyt::Pane* parent, f32 rowSpace, f32 halfLength);
    // (before the layout of the parent ends)
    void Finalize();
    void SetEntryNum(s32 entryNum, s32 scroll);
    // the touch input; true: the bar has changed and the layout of the parent has to be drawn again
    bool Update();
    // false: there is nothing to scroll in this direction
    bool Move(s32 step);
    s32 GetScroll() const { return m_Bar.GetScroll(); }

private:
    void SetLength(f32 halfLength);

    ::CommonScrollBar m_Bar;
    s32 m_RowNum;
    bool m_IsReady;
};
} // namespace menu
} // namespace leaf
