#pragma once

#include "types.h"
#include "ssys/st/dListNode.h"

namespace ssys::ma::lyt {
class ArcResAccReader;

// something drawn by the LayoutMgr: a node of its draw lists, sorted by the layer
class Base2D : public ::ssys::st::ListNode
{
public:
    Base2D() : m_Layer(0x80) {}

    virtual void DrawCached() = 0;                                                     // slot 0x08
    virtual void Animate() = 0;                                                        // slot 0x0C
    virtual bool Build(const char* name, const ArcResAccReader* arcReader, u32 cmdCacheSize) = 0; // slot 0x10
    virtual void DrawSave() = 0;                                                       // slot 0x14
    virtual void UpdateProj() = 0;                                                     // slot 0x18

    u8 m_Layer; // 0xC the lists draw smaller layers first
};
ASSERT_SIZE(Base2D, 0x10);
} // namespace ssys::ma::lyt
