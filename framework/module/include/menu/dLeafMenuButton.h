#pragma once

#include "types.h"
#include "Button/dButtonActionNode.h"

namespace leaf {
namespace menu {
// A button of the menu. The game animates its buttons with animation files; this one moves its panes itself: while it is
// touched or under the cursor it grows and its highlight fades in, when it is chosen it bounces.
class LeafMenuButton : public ::ButtonActionNode
{
public:
    LeafMenuButton() : m_pRoot(NULL), m_pHighlight(NULL), m_Level(0.0f), m_OkLeft(OK_EVERYWHERE), m_OkFrame(0), m_IsOk(false), m_IsImmediate(false), m_IsGrowing(true) {}

    // hitPane: where it is touched, root: what grows, highlight: what fades in (NULL: nothing)
    void Setup(ssys::ma::lyt::Layout* layout, const char* hitPane, const char* root, const char* highlight, s32 index,
               u32 input, SeID okSound);
    void SetShown(bool isShown);
    bool IsShown() const;
    // it can be used; the panes stay visible
    void SetEnabled(bool isEnabled);
    // without the bounce, e.g. when the line shows another entry
    void Rest();
    // A touch left of this place (on the board) only selects the button and does not press it. The A button always
    // presses it.
    void SetOkLeft(f32 x) { m_OkLeft = x; }
    // It acts at once and bounces meanwhile. (The control takes no input while a button bounces, so a cursor key right
    // after the A button would get lost.)
    void SetImmediate(bool isImmediate) { m_IsImmediate = isImmediate; }
    // the keys that press it from everywhere (BsMenuMgr::INPUT_...)
    void SetInput(u32 input) { m_Input = input; }
    // It keeps its size while it is touched or under the cursor. (For the lines: the selected one is yellow, also when
    // another button is touched.)
    void SetFixedSize() { m_IsGrowing = false; }
    // after it was chosen: false: it was only selected
    bool IsPressedOk() const { return m_IsOk; }

    static constexpr f32 OK_EVERYWHERE = -1000.0f;

    // called once per frame while it is active
    virtual void FUN_002b72e0();
    virtual void BeginSelectOk();
    virtual void EndSelectOk();
    virtual bool IsOkOngoing() const;
    virtual void DoOk();
    // (there are no animation files)
    virtual void Animate(ssys::ma::lyt::Animation& anim, bool set);

private:
    void UpdatePanes();

    nw::lyt::Pane* m_pRoot;
    nw::lyt::Pane* m_pHighlight;
    f32 m_Level; // 0: normal, 1: touched or under the cursor
    f32 m_OkLeft;
    s32 m_OkFrame; // the frames left of the bounce
    bool m_IsOk;
    bool m_IsImmediate;
    bool m_IsGrowing;
};
} // namespace menu
} // namespace leaf
