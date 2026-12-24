#pragma once

#include "types.h"
#include "nn/math/math_MTX34.h"
#include "nn/math/math_Vector2.h"
#include "nn/math/math_Vector3.h"
#include "nw/lyt/internal/lyt_PaneBase.h"
#include "nw/lyt/lyt_Types.h"
#include "nw/ut/ut_Color8.h"
#include "nw/ut/ut_LinkList.h"

namespace nw::lyt {
class AnimResource;
class AnimTransform;
class AnimationLink;
class DrawInfo;
class Drawer;
class Material;
class Pane;
struct PaneTypeInfo;
} // namespace nw::lyt

namespace nw::lyt::res {
struct Pane;
} // namespace nw::lyt::res

namespace nw::lyt {
// A pane of a layout: a node of the pane tree with its transformation, size, alpha and the animations bound to it.
class Pane : public ::nw::lyt::internal::PaneBase
{
public:
    typedef ut::LinkList<Pane, 4> PaneList;

    // the bits of m_Flag (also in res::Pane)
    enum Flag
    {
        FLAG_VISIBLE = 1 << 0,
        FLAG_INFLUENCED_ALPHA = 1 << 1,        // the alpha of the children is multiplied with it
        FLAG_LOCATION_ADJUST = 1 << 2,         // the size is scaled with DrawInfo::m_LocationAdjustScale
        FLAG_USER_ALLOCATED = 1 << 3,          // not deleted with its parent / layout
        FLAG_MTX_CONDITION_MASK = 3 << 4,      // the last form of the matrix (MTX_CONDITION_*)
        FLAG_USER_MTX = 1 << 6,                // m_Mtx is not calculated
        FLAG_USER_GLOBAL_MTX = 1 << 7          // m_GlbMtx is not calculated
    };

    explicit Pane(const res::Pane* pBlock);
    virtual ~Pane();

    virtual const PaneTypeInfo* GetRuntimeTypeInfo() const;
    virtual ut::Color8 GetVtxColor(u32 idx) const;
    virtual void SetVtxColor(u32 idx, ut::Color8 value);
    // the alpha (ANIMTARGET_PANE_ALPHA), else the vertex color element
    virtual u8 GetColorElement(u32 idx) const;
    virtual void SetColorElement(u32 idx, u8 value);
    virtual u8 GetVtxColorElement(u32 idx) const;
    virtual void SetVtxColorElement(u32 idx, u8 value);
    virtual u8 GetMaterialNum() const;
    virtual Material* GetMaterial(u32 idx);
    virtual Pane* FindPaneByName(const char* findName, bool bRecursive);
    virtual Material* FindMaterialByName(const char* findName, bool bRecursive);
    virtual void Animate(u32 option);
    virtual void AnimateSelf(u32 option);
    virtual void BindAnimation(AnimTransform* pAnimTrans, bool bRecursive, bool bDisable);
    virtual void UnbindAnimation(AnimTransform* pAnimTrans, bool bRecursive);
    virtual void UnbindAllAnimation(bool bRecursive);
    virtual void UnbindAnimationSelf(AnimTransform* pAnimTrans);
    virtual AnimationLink* FindAnimationLinkSelf(AnimTransform* pAnimTrans);
    virtual AnimationLink* FindAnimationLinkSelf(const AnimResource& animRes);
    virtual void SetAnimationEnable(AnimTransform* pAnimTrans, bool bEnable, bool bRecursive);
    virtual void SetAnimationEnable(const AnimResource& animRes, bool bEnable, bool bRecursive);
    virtual void CalculateMtx(const DrawInfo& drawInfo);
    // the pane (if visible) and its children are drawn with GL
    virtual void Draw(DrawInfo& drawInfo);
    virtual void DrawSelf(DrawInfo& drawInfo);
    // the GPU commands of the pane for Drawer; the end
    virtual u32* MakeUniformDataSelf(u32* pCommand, DrawInfo& drawInfo, Drawer& drawer);
    // the global matrix becomes the view matrix of the graphics resource
    virtual void LoadMtx(DrawInfo& drawInfo);
    void SetTranslate(const nn::math::VEC3& value)
    {
        m_Translate = value;
        m_Flag &= ~FLAG_MTX_CONDITION_MASK;
    }
    void SetScale(const nn::math::VEC2& value)
    {
        m_Scale = value;
        m_Flag &= ~FLAG_MTX_CONDITION_MASK;
    }

    Pane* m_pParent;                    // 0x0C
    PaneList m_ChildList;               // 0x10
    AnimationList m_AnimList;           // 0x1C
    nn::math::VEC3 m_Translate;         // 0x28
    nn::math::VEC3 m_Rotate;            // 0x34 in degrees
    nn::math::VEC2 m_Scale;             // 0x40
    Size m_Size;                        // 0x48
    nn::math::MTX34 m_Mtx;              // 0x50
    nn::math::MTX34 m_GlbMtx;           // 0x80
    const void* m_pExtUserDataList;     // 0xB0 the 'usd1' block behind the pane
    u8 m_Alpha;                         // 0xB4
    u8 m_GlbAlpha;                      // 0xB5
    u8 m_BasePosition;                  // 0xB6
    u8 m_Flag;                          // 0xB7
    char m_Name[17];                    // 0xB8
    char m_UserData[9];                 // 0xC9
    u8 m_Unknown0xD2[2];                // 0xD2
};
ASSERT_SIZE(Pane, 0xD4);
} // namespace nw::lyt
