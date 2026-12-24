#pragma once

#include "types.h"
#include "nw/lyt/lyt_GraphicsResource.h"

namespace ssys::ma::lyt {
class Base2D;

class LayoutMgr
{
public:
    LayoutMgr() = delete; // (the class is larger, only what is used is here)
    static LayoutMgr* Get() { return s_pInstance; }
    void Register(Base2D* b2d, bool bottomScreen);

    static LayoutMgr* s_pInstance;

    alignas(4) u8 m_DrawListA[0xC];                        // 0x04 the upper screen, LayoutList
    alignas(4) u8 m_DrawListB[0xC];                        // 0x10 the lower screen, LayoutList
    nw::lyt::GraphicsResource m_Resource;          // 0x1C
};
} // namespace ssys::ma::lyt
