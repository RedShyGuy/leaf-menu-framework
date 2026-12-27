#pragma once

#include "types.h"
#include "leaf/dEntry.h"
#include "menu/dLeafMenuCursor.h"
#include "menu/dLeafMenuMessage.h"
#include "Other/dLayout.h"

namespace leaf {
namespace menu {
// The bubble of a board with its buttons: OK, or Cancel and yes. While it is open nothing else on the board can be used.
class LeafMenuDialog
{
public:
    enum Button
    {
        BUTTON_OK,
        BUTTON_NO,
        BUTTON_YES,
        BUTTON_NUM,
    };

    // buttons: all of the control; those of the bubble are the last ones, from first on
    LeafMenuDialog(ButtonActionControl* control, LeafMenuCursor* cursor, LeafMenuButton* buttons, s32 first);

    // layout: the board (assets/Layout/parts/message.json)
    void SetupButtons(::Layout* layout);
    void SetupTexts(::Layout* layout) { m_Message.Setup(layout); }

    // a message or a question (LeafMenuMessage::Open)
    void Open(const char* file, const Message& message, bool canUndo);
    // every frame while it is open; true: it is away, and the owner turns its own buttons on again
    bool Update();
    // the function that comes next, after OK or yes (NULL: none), only once
    Message::Next TakeNext();

private:
    LeafMenuButton& GetButton(Button button) { return m_pButtons[m_First + button]; }
    void Decide(s32 button);

    ButtonActionControl* m_pControl;
    LeafMenuCursor* m_pCursor;
    LeafMenuButton* m_pButtons;
    s32 m_First;
    LeafMenuMessage m_Message;
    Message::Next m_Next;
    bool m_IsQuestion;
    bool m_HasCursor; // it was opened with the A button
};
} // namespace menu
} // namespace leaf
