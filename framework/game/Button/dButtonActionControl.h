#pragma once

#include "types.h"
#include "Bs/dBsMenuMgr.h"
#include "Button/dButtonActionNode.h"
#include "ssys/ma/lyt/dAnimation.h"
#include "ssys/st/dList.h"

namespace nw::lyt {
class Bounding;
} // namespace nw::lyt

namespace ssys::ma::lyt {
class Layout;
class ResAccInterface;
} // namespace ssys::ma::lyt

// The buttons of a menu layout: a list of ButtonActionNodes chosen by touch, by the hand cursor (circle pad), by the
// cursor keys or directly by their pad bits. Update calls the current state: the normal state handles the input, the
// where noted; the cursor of the menus (BsMenuMgr::m_HandGrabTimer) belongs to the control whose m_CursorTimer it holds.
class ButtonActionControl : public ::ssys::st::List
{
public:
    enum Flag
    {
        OK_DONE = 1,                  // a button was chosen (or the control was cancelled)
        IS_SELECTING_OK = 2,
        FLAG_4 = 4,
        DISABLED = 8,
        CURSOR_KEYS = 0x10,           // SetCursor
        FLAG_20 = 0x20,
        ENABLE_BUTTON_SHORTCUT = 0x40,
        FLAG_80 = 0x80,
        FLAG_100 = 0x100,
    };

    enum Flag2
    {
        ENABLE_TOUCH = 0x1,
        ENABLE_CURSOR = 0x2,
        ENABLE_CURSOR_PERMANENT = 0x4,
        ENABLE_NODE_SHORTCUT = 0x8,
        CAN_RELEASE = 0x10,
        WAIT_FOR_SELECT_RELEASE = 0x20,
        NODE_OK_IMMEDIATE = 0x40,
    };

    typedef bool (*Predicate)();
    typedef void (ButtonActionControl::*Func)();

    struct Description
    {
        ssys::ma::lyt::ResAccInterface* resAcc;  // 0x00
        ssys::ma::lyt::Layout* layout;           // 0x04
        nw::lyt::Bounding* bounding;             // 0x08
        const char* touch;                       // 0x0C the names of the animations
        const char* select;                      // 0x10
        const char* touchOk;                     // 0x14
        const char* selectOk;                    // 0x18
        s32 cursorTimer;                         // 0x1C
        Predicate checkInput;                    // 0x20
    };

    ButtonActionControl();
    virtual ~ButtonActionControl();
    virtual void Update();
    virtual void Reset();
    // the touch input
    virtual void Process();
    // the pad input (buttons, hand cursor and cursor keys)
    virtual void ProcessOk();
    // the pad bits of the buttons
    virtual bool CheckInputForNode();
    // the cursor keys
    virtual void CheckInputForNodeOk();
    // the hand cursor
    virtual void CheckInputForNodeTouch();
    virtual void CheckRelease();
    // a button that requested to be chosen (NODE_OK_IMMEDIATE)
    virtual bool UpdateCurrentTouched();
    // chooses the current button: its ok animations play in State_Selecting
    virtual void SelectCurrent();
    virtual void FUN_002f6ee4();
    virtual void OnBegin();
    // a state for the derived controls (m_pFunc; empty here)
    virtual void FUN_002f7300();

    void Initialize(ButtonActionControl::Description const&, char const*);
    void AddNode(ButtonActionNode*, bool);
    s32 GetPressedIndex() const;
    bool IsSelectOkDone() const;
    void UnselectActive();
    void SetCursor(bool enable);

    //
    // the cursor keys with the default bits of the cursor input
    void InitializeCursor(bool enable);
    void SelectByIndex(s32 index);
    // the hand cursor of the menus is disabled
    static void DisableHandCursor();
    bool IsCurrentPressed() const
    {
        if (m_pCurrent == NULL) {
            return false;
        }
        return m_pCurrent->m_IsPressed;
    }
    // the cursor keys towards the next / previous button (two pairs of pad bits, each enabled by m_CursorInput)
    bool IsNextPressed() const
    {
        if ((m_CursorInput & 0x42000) != 0) {
            if (BsMenuMgr::s_pInstance->IsTrigOrRepeat(0x2000) || BsMenuMgr::s_pInstance->IsTrigOrRepeat(0x40000)) {
                return true;
            }
        }
        if ((m_CursorInput & 0x10800) != 0) {
            if (BsMenuMgr::s_pInstance->IsTrigOrRepeat(0x800) || BsMenuMgr::s_pInstance->IsTrigOrRepeat(0x10000)) {
                return true;
            }
        }
        return false;
    }
    bool IsPrevPressed() const
    {
        if ((m_CursorInput & 0x21000) != 0) {
            if (BsMenuMgr::s_pInstance->IsTrigOrRepeat(0x1000) || BsMenuMgr::s_pInstance->IsTrigOrRepeat(0x20000)) {
                return true;
            }
        }
        if ((m_CursorInput & 0x4400) != 0) {
            if (BsMenuMgr::s_pInstance->IsTrigOrRepeat(0x400) || BsMenuMgr::s_pInstance->IsTrigOrRepeat(0x4000)) {
                return true;
            }
        }
        return false;
    }

    void SetFlags(u32 flags, bool set = true)
    {
        if (set) {
            m_Flags |= flags;
        } else {
            m_Flags &= ~flags;
        }
    }
    ButtonActionNode* GetCurrent() { return m_pCurrent; }
    bool HasCurrent() const { return m_pCurrent != NULL; }
    bool IsSelectOkOngoing() const { return m_pFunc == &ButtonActionControl::State_Selecting; }

    void State_Selecting();

    ssys::ma::lyt::Layout* m_pLayout;         // 0x0C
    ssys::ma::lyt::Animation m_Touch;         // 0x10 (given to the buttons)
    ssys::ma::lyt::Animation m_Select;        // 0x38
    ssys::ma::lyt::Animation m_TouchOk;       // 0x60
    ssys::ma::lyt::Animation m_SelectOk;      // 0x88
    nw::lyt::Bounding* m_pBounding;           // 0xB0 touches outside of it are ignored
    ButtonActionNode* m_pCurrent;             // 0xB4
    Func m_pFunc;                             // 0xB8 the state
    Predicate m_pCheckInput;                  // 0xC0 called when no key of the cursor was pressed
    u32 m_CursorInput;                        // 0xC4 the pad bits that bring the hand cursor (and the cursor keys)
    u32 m_ReleaseInput;                       // 0xC8 the pad bits that cancel
    // the cursor id of the control (see BsMenuMgr::m_HandGrabTimer)
    s32 m_CursorTimer;                        // 0xCC
    u16 m_Flags2;                             // 0xD0 Flag2
    u8 m_CurrentIndex;                        // 0xD2 the index of the current button among the active ones
    // the hand cursor comes when a touch is released outside of the buttons
    bool m_EnableCursorOnRelease;             // 0xD3
    u32 m_Flags;                              // 0xD4 Flag
    s32 m_Counter;                            // 0xD8 the frames a repeating button is held
    s32 m_MaxCounter;                         // 0xDC 11 before the first repeat, 3 after it
    u8 m_IsFirstRepeat;                       // 0xE0
    u8 _paddingE1[3];                         // 0xE1
};
ASSERT_SIZE(ButtonActionControl, 0xE4);
