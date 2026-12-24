#pragma once

#include "types.h"

namespace nw::lyt {
class AnimTransform;
} // namespace nw::lyt

namespace ssys::ma::lyt {
class FrameCtrl
{
public:
    FrameCtrl()
        : m_FrameCount(0.0f), m_Frame(0.0f), m_PrevFrame(0.0f), m_FrameIncrease(1.0f), m_Loop(0), m_pAnimTransform(NULL)
    {
    }
    virtual ~FrameCtrl() {}
    virtual void SetFrame(f32 frame);

    f32 m_FrameCount;                          // 0x04
    f32 m_Frame;                               // 0x08
    f32 m_PrevFrame;                           // 0x0C
    f32 m_FrameIncrease;                       // 0x10
    u8 m_Loop;                                 // 0x14 LoopFlag
    nw::lyt::AnimTransform* m_pAnimTransform;  // 0x18
};
ASSERT_SIZE(FrameCtrl, 0x1C);
} // namespace ssys::ma::lyt
