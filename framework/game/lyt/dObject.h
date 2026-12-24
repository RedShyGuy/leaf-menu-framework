#pragma once

#include "types.h"
#include "nw/ut/internal/ut_LinkListImpl.h"
#include "nw/ut/ut_LinkList.h"
#include "ssys/ma/lyt/dLayout.h"

namespace lyt {
class AnmObject;
} // namespace lyt

namespace sead {
class Heap;
} // namespace sead

namespace ssys::ma::lyt {
class ArcResAccReader;
} // namespace ssys::ma::lyt

namespace lyt {
// A layout of the game on the lower screen: an ssys layout with its animations (AnmObject), in a global list sorted
// by priority that is calculated and drawn each frame, optionally attached to a pane of a parent object (its root
// pane becomes a child of that pane), with helpers for the text boxes (texts of the message file with their style,
// shrinking the font to the width, cutting the text to a number of lines).
class Object
{
public:
    typedef nw::ut::LinkList<Object, 0xC> ChildList;
    typedef nw::ut::LinkList<AnmObject, 0x20> AnmObjectList;

    struct FontSizeEntry;
    typedef nw::ut::LinkList<FontSizeEntry, 0xC> FontSizeList;

    // the values of m_State
    enum State
    {
        STATE_NONE,
        STATE_1,
        STATE_CHANGED = 2,  // panes were changed: the layout is animated in the next Calc
        STATE_FROZEN = 3    // Calc does nothing
    };

    Object(u32 unknown, s32 priority, sead::Heap* heap);
    virtual ~Object();
    // the animations advance; with isAnimate the layout is animated if something changed, else the parent is told
    virtual void Calc(bool isAnimate);
    // the layout is registered for drawing (a child is drawn with its parent)
    virtual void Draw();
    nw::ut::LinkListNode m_Link;                 // 0x004 in s_List
    nw::ut::LinkListNode m_ChildLink;            // 0x00C in the child list of the parent
    AnmObjectList m_AnmObjectList;               // 0x014
    ssys::ma::lyt::ArcResAccReader* m_pArcReader; // 0x020
    sead::Heap* m_pHeap;                         // 0x024 the AnmObjects and lists (NULL: the heap of the layouts)
    ssys::ma::lyt::Layout m_Layout;              // 0x028
    ChildList* m_pChildren;                      // 0x174 (made by Build)
    Object* m_pParent;                           // 0x178
    u32 m_Unknown0x17C;                          // 0x17C (from the constructor; TextArea passes a field of itself)
    s32 m_Priority;                              // 0x180
    s32 m_State;                                 // 0x184 State
    bool m_IsEnabled;                            // 0x188 calculated and drawn by CalcAll / DrawAll
    bool m_IsAnimated;                           // 0x189 an animation was applied (by this object or a child)
    u8 m_Unknown0x18A;                           // 0x18A
    char m_ParentPaneName[17];                   // 0x18B the pane of the parent the root pane is attached to
    u32 m_Unknown0x19C;                          // 0x19C
    f32 m_SoundPan;                              // 0x1A0 (the game plays the sounds of its buttons with it)
    FontSizeList m_FontSizeList;                 // 0x1A4
};
ASSERT_SIZE(Object, 0x1B0);
} // namespace lyt
