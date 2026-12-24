#include "menu/dLeafMenuPane.h"

#include "nw/lyt/lyt_Pane.h"
#include "Other/dPaneVisible.h"
#include "sead/seadFixedSafeString.h"

namespace leaf {
namespace menu {
namespace pane {
namespace {
// (the names of the panes have at most 16 letters)
typedef sead::FixedSafeString<17> PaneName;

const f32 POP_SCALES[POP_FRAMES + 1] = {0.0f, 0.4f, 0.7f, 0.9f, 1.02f, 1.05f, 1.02f, 1.0f};

nw::lyt::Pane* FindPart(::Layout& layout, const char* name, const char* part)
{
    PaneName partName;
    partName.format("%s_%s", name, part);
    return layout.FindPane(partName.getCString());
}

// a middle and an end at each side
void SetStripWidth(nw::lyt::Pane* left, nw::lyt::Pane* middle, nw::lyt::Pane* right, f32 width)
{
    const f32 end = left->m_Size.width;
    const f32 x = (width - end) * 0.5f;
    left->SetTranslate(nn::math::VEC3(-x, left->m_Translate.y, 0.0f));
    right->SetTranslate(nn::math::VEC3(x, right->m_Translate.y, 0.0f));
    middle->m_Size.width = width - 2.0f * end;
}
} // namespace

void SetVisible(::Layout& layout, const char* name, bool isVisible)
{
    SetFlagVisible(layout.FindPane(name), isVisible);
}

void SetPillWidth(::Layout& layout, const char* name, f32 width)
{
    SetStripWidth(FindPart(layout, name, "L"), FindPart(layout, name, "C"), FindPart(layout, name, "R"), width);
}

void SetPanelWidth(::Layout& layout, const char* name, f32 width, const char* parts)
{
    for (const char* part = parts; *part != 0; part++) {
        if (*part == 'C') {
            FindPart(layout, name, "C")->m_Size.width = width;
        } else if (*part == 'T') {
            SetStripWidth(FindPart(layout, name, "TL"), FindPart(layout, name, "TC"), FindPart(layout, name, "TR"), width);
        } else {
            SetStripWidth(FindPart(layout, name, "BL"), FindPart(layout, name, "BC"), FindPart(layout, name, "BR"), width);
        }
    }
}

void SetPopFrame(nw::lyt::Pane* pane, s32 frame)
{
    const f32 scale = POP_SCALES[frame];
    pane->SetScale(nn::math::VEC2(scale, scale));
}
} // namespace pane
} // namespace menu
} // namespace leaf
