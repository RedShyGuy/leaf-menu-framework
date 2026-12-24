#pragma once

#include "types.h"
#include "nn/math/math_MTX34.h"
#include "nn/math/math_Vector3.h"
#include "nw/lyt/lyt_DrawInfo.h"
#include "nw/lyt/lyt_GraphicsResource.h"
#include "nw/lyt/lyt_Layout.h"
#include "ssys/ma/lyt/dBase2D.h"
#include "ssys/ma/lyt/dDummyLayout.h"
#include "ssys/ma/lyt/dLayoutMgr.h"

namespace nw::lyt {
class Pane;
class TextBox;
} // namespace nw::lyt

namespace ssys::ma::lyt {
class ArcResAccReader;

// a layout file (BCLYT) of the game: the nw layout, its draw info and camera, and a saved command list of its drawing
class Layout : public ::ssys::ma::lyt::Base2D
{
public:
    Layout()
        : m_pArcReader(NULL), m_CameraPos(0.0f, 0.0f, 1.0f), m_AnimateOption(0), m_Cmdlist(0), m_SavedBufferOffset(0),
          m_SavedBufferSize(0), m_SavedRequestOffset(0), m_SavedRequestSize(0), m_SavedStateMask(0), m_CmdlistStorageSize(0),
          m_IsCopyCmd(false), m_AnimateDone(false), m_IsViewUpdated(false), m_IsProjUpdated(false), m_IsStereo(false),
          m_IsPerspective(false), m_IsAnimationChanged(0), m_Parallax(0.0f), m_PrevParallax(0.0f), m_StereoDistance(0.0f),
          m_CameraDistance(0.0f), m_DrawMode(0), m_IsScissorEnable(false), m_ScissorWidth(0.0f), m_ScissorHeight(0.0f)
    {
        m_DrawInfo.m_pGraphicsResource = GetGraphicsResource();
    }
    virtual ~Layout();
    // draws the saved command list
    void DrawCached();
    // animates the panes and calculates the view and the matrices
    void Animate();
    // the layout name of arcReader (NULL: the reader of the layout); true if it was built already
    bool Build(const char* name, const ArcResAccReader* arcReader, u32 cmdCacheSize);
    // saves the drawing of the panes into the command list after Animate
    void DrawSave();
    // the projection matrix of the layout rectangle
    void UpdateProj();

    void UnbindAllAnimation() { m_Layout.nw::lyt::Layout::UnbindAllAnimation(); }
    nw::lyt::Pane* FindPane(const char* name);
    nw::lyt::TextBox* FindTextBox(const char* name);
    nw::lyt::Pane* GetRootPane() { return m_Layout.GetRootPane(); }

    // (inline) the graphics resource of the LayoutMgr
    static nw::lyt::GraphicsResource* GetGraphicsResource();

    DummyLayout m_Layout;                // 0x10
    nw::lyt::DrawInfo m_DrawInfo;        // 0x30
    nn::math::MTX34 m_InvViewMtx;        // 0xBC the inverse of the view matrix (without 3D)
    ArcResAccReader* m_pArcReader;       // 0xEC
    nn::math::VEC3 m_CameraPos;          // 0xF0 the camera looks at the origin (z: without 3D)
    u32 m_AnimateOption;                 // 0xFC
    u32 m_Cmdlist;                       // 0x100 the command list of the saved drawing
    u32 m_SavedBufferOffset;             // 0x104 the saved part of it (nngxStopCmdlistSave)
    s32 m_SavedBufferSize;               // 0x108
    s32 m_SavedRequestOffset;            // 0x10C
    s32 m_SavedRequestSize;              // 0x110
    u32 m_SavedStateMask;                // 0x114
    u32 m_CmdlistStorageSize;            // 0x118
    bool m_IsCopyCmd;                    // 0x11C the saved commands are copied when drawn
    bool m_AnimateDone;                  // 0x11D animated since the last DrawSave
    bool m_IsViewUpdated;                // 0x11E
    bool m_IsProjUpdated;                // 0x11F
    bool m_IsStereo;                     // 0x120 with the 3D effect
    bool m_IsPerspective;                // 0x121 else orthographic
    u8 m_IsAnimationChanged;             // 0x122 set by the buttons when they change an animation; cleared by Animate
    f32 m_Parallax;                      // 0x124 in pixels of the upper screen
    f32 m_PrevParallax;                  // 0x128
    f32 m_StereoDistance;                // 0x12C the camera z with 3D
    f32 m_CameraDistance;                // 0x130 perspective: the distance at which the layout fills the view
    u32 m_DrawMode;                      // 0x134 DrawMode
    bool m_IsScissorEnable;              // 0x138
    f32 m_ScissorX;                      // 0x13C the scissor rectangle in the layout
    f32 m_ScissorY;                      // 0x140
    f32 m_ScissorWidth;                  // 0x144
    f32 m_ScissorHeight;                 // 0x148
};
ASSERT_SIZE(Layout, 0x14C);
} // namespace ssys::ma::lyt

inline nw::lyt::GraphicsResource* ssys::ma::lyt::Layout::GetGraphicsResource()
{
    return &LayoutMgr::Get()->m_Resource;
}
