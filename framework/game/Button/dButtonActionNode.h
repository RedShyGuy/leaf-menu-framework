#pragma once

#include "types.h"
#include "Sound/dSoundLabel.h"
#include "nn/math/math_Vector2.h"
#include "ssys/ma/lyt/dAnimation.h"
#include "ssys/st/dListNode.h"

namespace nn::math {
struct VEC3;
} // namespace nn::math

namespace nw::lyt {
class Group;
class Pane;
} // namespace nw::lyt

namespace ssys::ma::lyt {
class Layout;
} // namespace ssys::ma::lyt

// A button of a menu layout: a pane with four animations (touched, selected, and their "ok" animations played when it
// is chosen) and two sounds. The ButtonActionControl that holds it in its list drives it. Class, slot and member names
class ButtonActionNode : public ::ssys::st::ListNode
{
public:
    // called with the position of the hand cursor on the button instead of moving the cursor
    typedef void (*CursorCallback)(const nn::math::VEC3* pos, s32 index);

    struct Info
    {
        nw::lyt::Pane* pane;            // 0x00
        nw::lyt::Group* group;          // 0x04 the animations are bound to the group (else to the whole layout)
        nn::math::VEC2 pos;             // 0x08 the offset of the hand cursor from the pane
        u32 input;                      // 0x10 the pad bits that choose the button directly
        s32 index;                      // 0x14
        CursorCallback cursorCallback;  // 0x18
    };

    ButtonActionNode();
    virtual ~ButtonActionNode();
    virtual bool IsActivated() const;
    virtual void ResetSelect();
    // called once per frame for the active buttons (empty here)
    virtual void FUN_002b72e0();
    virtual bool IsTouch() const;
    virtual bool IsCursorHover() const;
    virtual void TouchSelect(bool touch, bool sound);
    virtual void Select(bool select, bool sound);
    virtual void BeginSelectOk();
    virtual void EndSelectOk();
    virtual bool IsOkOngoing() const;
    virtual void DoOk();
    virtual void Animate(ssys::ma::lyt::Animation& anim, bool set);
    virtual void PlayOkSound();
    virtual void PlaySound();

    void Initialize(ButtonActionNode::Info const&);
    void SetOkSoundEnabled(bool set) { m_OkSoundEnabled = set; }
    void SetSeOk(SeID id) { m_SeOk = id; }
    void Deactivate() { m_IsActive = false; }
    void Activate() { m_IsActive = true; }
    s32 GetIndex() const { return m_Index; }

    nw::lyt::Pane* m_pPane;                   // 0x0C
    nw::lyt::Group* m_pGroup;                 // 0x10
    nn::math::VEC2 m_Position;                // 0x14 the offset of the hand cursor
    ssys::ma::lyt::Layout* m_pLayout;         // 0x1C
    ssys::ma::lyt::Animation m_Touch;         // 0x20
    ssys::ma::lyt::Animation m_Select;        // 0x48
    ssys::ma::lyt::Animation m_TouchOk;       // 0x70
    ssys::ma::lyt::Animation m_SelectOk;      // 0x98
    CursorCallback m_pCursorCallback;         // 0xC0
    u32 m_Input;                              // 0xC4
    s32 m_Index;                              // 0xC8
    SeID m_SeOk;                              // 0xCC
    SeID m_Se;                                // 0xD0
    s16 m_SoundValue;                         // 0xD4
    u8 m_IsOkRequested;                       // 0xD6
    bool m_IsPressed;                         // 0xD7 touched or selected
    u8 m_Unknown0xD8;                         // 0xD8
    bool m_IsActive;                          // 0xD9
    bool m_OkSoundEnabled;                    // 0xDA
    bool m_SoundEnabled;                      // 0xDB
    bool m_SoundMode;                         // 0xDC true: SoundMgr::SPlaySystemSound
    bool m_IsRepeat;                          // 0xDD
    u8 m_Unknown0xDE;                         // 0xDE (only GridButtonNode uses it: its switch state)
    u8 _paddingDF;                            // 0xDF
};
ASSERT_SIZE(ButtonActionNode, 0xE0);
