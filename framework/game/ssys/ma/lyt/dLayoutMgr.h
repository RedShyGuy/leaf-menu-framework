#pragma once

#include "types.h"
#include "nw/lyt/lyt_GraphicsResource.h"
#include "ssys/st/dList.h"

namespace ssys::ma::lyt {
class Base2D;

class LayoutMgr
{
public:
    LayoutMgr() = delete; // (the class is larger, only what is used is here)
    static LayoutMgr* Get() { return s_pInstance; }
    void Register(Base2D* b2d, bool bottomScreen);

    static LayoutMgr* s_pInstance;

    virtual ~LayoutMgr();

    st::List m_DrawListA;                          // 0x04 the layouts of the upper screen in this frame
    st::List m_DrawListB;                          // 0x10 the lower screen
    nw::lyt::GraphicsResource m_Resource;          // 0x1C
};
static_assert(offsetof(LayoutMgr, m_Resource) == 0x1C);
} // namespace ssys::ma::lyt
