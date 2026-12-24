#pragma once

#include "types.h"

namespace nw::lyt {
class ResourceAccessor;
} // namespace nw::lyt

namespace ssys::ma::lyt {
// the access to the resources of layouts
class ResAccInterface
{
public:
    explicit ResAccInterface(nw::lyt::ResourceAccessor* accessor) : m_pResourceAccessor(accessor), m_pData(NULL) {}
    virtual ~ResAccInterface() {}

    nw::lyt::ResourceAccessor* m_pResourceAccessor; // 0x4
    const void* m_pData;                            // 0x8 the archive
};
ASSERT_SIZE(ResAccInterface, 0xC);
} // namespace ssys::ma::lyt
