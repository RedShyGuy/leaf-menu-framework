#pragma once

#include "types.h"
#include "nn/math/math_MTX34.h"
#include "nn/math/math_Vector2.h"

namespace nw::lyt {
class GraphicsResource;
class Layout;

// The state of a layout drawing: the matrices, the alpha of the parents and the graphics
// resource. Member.
class DrawInfo
{
public:
    struct Flag
    {
        u32 isInfluencedAlpha : 1;          // the global alpha applies (a parent influences it)
        u32 isLocationAdjust : 1;           // panes with FLAG_LOCATION_ADJUST are scaled
        u32 isInvisiblePaneCalculateMtx : 1; // the matrices of invisible panes are calculated
        u32 reserve : 29;
    };

    DrawInfo();
    virtual ~DrawInfo();

    alignas(4) u8 m_ProjMtx[0x40];                  // 0x04, nn::math::MTX44
    nn::math::MTX34 m_ViewMtx;                  // 0x44
    nn::math::VEC2 m_LocationAdjustScale;       // 0x74
    f32 m_GlobalAlpha;                          // 0x7C
    GraphicsResource* m_pGraphicsResource;      // 0x80
    Layout* m_pLayout;                          // 0x84 the layout being drawn
    Flag m_Flag;                                // 0x88
};
ASSERT_SIZE(DrawInfo, 0x8C);
} // namespace nw::lyt
