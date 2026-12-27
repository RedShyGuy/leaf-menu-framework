#pragma once

#include "types.h"
#include "Button/dButtonActionControl.h"
#include "menu/dLeafMenuButton.h"

namespace leaf {
namespace menu {
// The cursor keys of a board: which of its buttons is the current one of the control (ButtonActionControl of the game).
class LeafMenuCursor
{
public:
    // the owner of the cursor (as the lists and the number pad of the game)
    static const s32 TIMER = 7;
    static const s32 BUTTON_NONE = -1;

    // buttons: all of the control, in its order
    LeafMenuCursor(ButtonActionControl* control, LeafMenuButton* buttons) : m_pControl(control), m_pButtons(buttons) {}

    // false: no touch and no key does anything
    void SetEnabled(bool isEnabled);
    // where the cursor keys start, without a cursor
    void SetStart(s32 button);
    // the button the cursor keys start at
    void SetFirst(s32 button);
    // The cursor comes to the button. (The game uses the first press after a touch or after the number pad only to bring the
    // cursor back.)
    void Focus(s32 button);
    // the cursor is on a button
    bool IsShown() const;
    // after a touch beside the buttons no button is current, and the cursor keys would do nothing: they start again
    void Restart();
    // For two buttons side by side: the control only knows up and down, so it gets no cursor keys (until InitializeCursor), and
    // MoveSideways moves the cursor. Call the second one in every frame.
    void BeginSideways();
    void MoveSideways(s32 left, s32 right);
    // the button that was pressed, when its bounce is over (BUTTON_NONE: none)
    s32 TakePressed();

private:
    ButtonActionControl* m_pControl;
    LeafMenuButton* m_pButtons;
};
} // namespace menu
} // namespace leaf
