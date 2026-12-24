#pragma once

#include "types.h"
#include "nw/lyt/lyt_Layout.h"

namespace nw::lyt {
class AnimResource;
class AnimTransform;
class ResourceAccessor;
} // namespace nw::lyt

namespace ssys::ma::lyt {
// the nw layout of ssys: the animation transforms it makes do not stay in its list (the owner deletes them), and an
// animation with groups gets one transform per group
class DummyLayout : public ::nw::lyt::Layout
{
public:
    DummyLayout() {} // (inline)
    virtual ~DummyLayout(); // falls into the destructor of nw::lyt::Layout
    nw::lyt::AnimTransform* CreateAnimTransform(const void* animResBuf, nw::lyt::ResourceAccessor* pResAcsr);
    bool BindAnimationAuto(const nw::lyt::AnimResource& animRes, nw::lyt::ResourceAccessor* pResAcsr);
};
ASSERT_SIZE(DummyLayout, 0x20);
} // namespace ssys::ma::lyt
