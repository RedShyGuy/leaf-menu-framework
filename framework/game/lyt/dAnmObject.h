#pragma once

#include "types.h"
#include "nw/ut/internal/ut_LinkListImpl.h"
#include "ut/dFrameController.h"

namespace nw::lyt {
class AnimTransform;
class Group;
class Pane;
} // namespace nw::lyt

namespace lyt {
class AnmObject : public ::ut::FrameController
{
public:
    // the animation of the panes of a group (bound here)
    AnmObject(nw::lyt::AnimTransform* animTransform, nw::lyt::Group* group, bool isShared);
    // the animation of a single pane, already bound to it
    AnmObject(nw::lyt::AnimTransform* animTransform, nw::lyt::Pane* pane, void* unknown, bool isShared);
    virtual ~AnmObject();

    bool Calc();
    void Restart();
    void Play();
    void Stop();

    // the panes are animated once with the frame
    void ApplyFrame(f32 frame);
    nw::ut::LinkListNode m_Link;               // 0x20 in the list of the lyt::Object
    nw::lyt::AnimTransform* m_pAnimTransform;  // 0x28
    nw::lyt::Group* m_pGroup;                  // 0x2C NULL: the animation of m_pPane
    void* m_pUnknown;                          // 0x30 (NULL wherever it is built)
    nw::lyt::Pane* m_pPane;                    // 0x34
    bool m_IsShared;                           // 0x38 the animation transform is not owned (not deleted)
};
ASSERT_SIZE(AnmObject, 0x3C);
} // namespace lyt
