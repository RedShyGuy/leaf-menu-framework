#pragma once

#include "types.h"
#include "leaf/dEntry.h"
#include "menu/dLeafMenuText.h"
#include "Other/dLayout.h"
#include "Other/dTenkeyPad.h"

namespace leaf {
namespace menu {
// The input of a number: the number pad of the game (TenkeyPad) and, on our board, the number and its maximum. The pad has
// a layout of its own that comes from below; MoveWith lets it move with the board as one piece.
class LeafMenuNumber
{
public:
    LeafMenuNumber() : m_pLayout(NULL), m_ShownValue(0), m_IsReady(false) {}

    // call it until it is true
    bool Read() { return m_Pad.ReadArchive(); }
    // layout: the board
    void Setup(::Layout* layout);
    void Finalize();
    void Draw() { m_Pad.Draw(); }

    // the pad with the value of the entry starts to come in
    void Open(const Entry& entry);
    // the pad starts to go away
    void Close();
    // call it in every frame from Open on, until the pad is away
    void Update();
    // the pad is coming in or going away
    bool IsMoving() const { return m_Pad.IsBusy(); }
    // y: that of the board, after Update
    void MoveWith(f32 y);
    // the pad is gone at once (it can only be opened when its animation has ended)
    void EndClose();

    // a digit is being pressed
    bool IsPressing() const { return m_Pad.m_Control.IsSelectOkDone() || m_Pad.m_Control.IsSelectOkOngoing(); }
    // no more digits
    void Disable() { m_Pad.Disable(); }
    s32 GetValue() const { return static_cast<s32>(m_Pad.m_Value); }
    // the inputs of the hand cursor (the buttons of the board use the same)
    u32 GetCursorInput() const { return m_Pad.m_Control.m_CursorInput; }

private:
    // the digit that is being pressed makes the number larger than the maximum
    bool IsDigitTooMuch();
    // the maximum is red after a digit that was too much
    void SetMaxColor(bool isOver);

    ::TenkeyPad m_Pad;
    ::Layout* m_pLayout;
    LeafMenuSized<LeafMenuLabel, 12> m_Value;
    LeafMenuSized<LeafMenuLabel, 20> m_Max;
    LeafMenuSized<LeafMenuLabel, 20> m_MaxOver;
    u64 m_ShownValue;
    bool m_IsReady;
};
} // namespace menu
} // namespace leaf
