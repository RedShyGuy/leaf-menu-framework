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

struct Color
{
    f32 r;
    f32 g;
    f32 b;
};

Color ToColor(u32 value)
{
    return {static_cast<f32>(value >> 16 & 0xFF), static_cast<f32>(value >> 8 & 0xFF), static_cast<f32>(value & 0xFF)};
}

Color Mix(const Color& a, const Color& b, f32 rate)
{
    return {a.r + (b.r - a.r) * rate, a.g + (b.g - a.g) * rate, a.b + (b.b - a.b) * rate};
}

void SetGradient(nw::lyt::Pane* pane, const Color& top, const Color& bottom)
{
    for (u32 i = 0; i < 4; i++) {
        // (the corners: two above, two below)
        const Color& color = i < 2 ? top : bottom;
        pane->SetVtxColor(i, nw::ut::Color8(static_cast<u8>(color.r), static_cast<u8>(color.g), static_cast<u8>(color.b), 0xFF));
    }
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

void SetPanelColor(::Layout& layout, const char* name, u32 top, u32 bottom)
{
    const Color first = ToColor(top);
    const Color last = ToColor(bottom);
    const f32 radius = FindPart(layout, name, "TC")->m_Size.height;
    nw::lyt::Pane* middle = FindPart(layout, name, "C");
    const f32 rate = radius / (middle->m_Size.height + 2.0f * radius);
    const Color upper = Mix(first, last, rate);
    const Color lower = Mix(first, last, 1.0f - rate);
    SetGradient(middle, upper, lower);
    const char* const above[] = {"TL", "TC", "TR"};
    for (const char* part : above) {
        SetGradient(FindPart(layout, name, part), first, upper);
    }
    const char* const below[] = {"BL", "BC", "BR"};
    for (const char* part : below) {
        SetGradient(FindPart(layout, name, part), lower, last);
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
