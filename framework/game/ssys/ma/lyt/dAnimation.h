#pragma once

#include "types.h"
#include "ssys/ma/lyt/dFrameCtrl.h"

namespace nw::lyt {
class AnimationLink;
} // namespace nw::lyt

namespace ssys::ma::lyt {
class Animation : public ::ssys::ma::lyt::FrameCtrl
{
public:
    Animation()
        : m_IsBound(0), m_EntryCount(0), m_pEntries(NULL), m_IsDescendingBind(false)
    {
    }
    virtual ~Animation();

    u8 m_IsBound;                        // 0x1C
    u16 m_EntryCount;                    // 0x1E
    nw::lyt::AnimationLink* m_pEntries;  // 0x20
    bool m_IsDescendingBind;             // 0x24
};
ASSERT_SIZE(Animation, 0x28);
} // namespace ssys::ma::lyt
