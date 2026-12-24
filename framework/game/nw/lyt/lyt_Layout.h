#pragma once

#include <new>

#include "types.h"
#include "nw/lyt/lyt_Types.h"
#include "nw/ut/ut_LinkList.h"

namespace nw::font {
template <typename T> class TagProcessorBase;
} // namespace nw::font

namespace nw::lyt {
class AnimResource;
class AnimTransform;
class DrawInfo;
class GroupContainer;
class Pane;
class ResourceAccessor;
struct ResBlockSet;

// A layout built from a BCLYT file: the pane tree, the groups and the animations. The memory of all layout objects
// comes from the allocators (AllocMemory / AllocDeviceMemory).
class Layout
{
public:
    typedef ut::LinkList<AnimTransform, 4> AnimTransformList;

    Layout();
    virtual ~Layout();
    virtual bool Build(const void* lytResBuf, ResourceAccessor* pResAcsr);
    // a new animation in the list
    virtual AnimTransform* CreateAnimTransform();
    virtual AnimTransform* CreateAnimTransform(const void* animResBuf, ResourceAccessor* pResAcsr);
    virtual AnimTransform* CreateAnimTransform(const AnimResource& animRes, ResourceAccessor* pResAcsr);
    virtual void DeleteAnimTransform(AnimTransform* pAnimTrans);
    virtual void BindAnimation(AnimTransform* pAnimTrans);
    virtual void UnbindAnimation(AnimTransform* pAnimTrans);
    virtual void UnbindAllAnimation();
    // a new animation bound to the groups of the tag of the resource (all panes without a tag) and
    // to the panes that share animations; false if a group or pane is missing
    virtual bool BindAnimationAuto(const AnimResource& animRes, ResourceAccessor* pResAcsr);
    virtual void SetAnimationEnable(AnimTransform* pAnimTrans, bool bEnable);
    virtual void Animate(u32 option);
    virtual void CalculateMtx(const DrawInfo& drawInfo);
    // the panes with GL
    virtual void Draw(DrawInfo& drawInfo);
    // the tag processor of all text boxes
    virtual void SetTagProcessor(font::TagProcessorBase<wchar_t>* pTagProcessor);
    virtual Pane* BuildPaneObj(s32 kind, const void* dataPtr, const ResBlockSet& resBlockSet);
    Pane* GetRootPane() const { return m_pRootPane; }

    AnimTransformList m_AnimTransList;      // 0x04
    Pane* m_pRootPane;                      // 0x10
    GroupContainer* m_pGroupContainer;      // 0x14
    Size m_LayoutSize;                      // 0x18
};
ASSERT_SIZE(Layout, 0x20);
} // namespace nw::lyt
