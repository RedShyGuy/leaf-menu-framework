#pragma once

#include "types.h"
#include "leaf/dEntry.h"
#include "menu/dLeafMenuParagraph.h"
#include "menu/dLeafMenuText.h"
#include "menu/dLeafMenuTicker.h"
#include "Other/dLayout.h"

namespace leaf {
namespace menu {
// The bubble in which the menu speaks to the player: a message with an OK button (leaf/dEntry.h), or the question before a
// button that cannot be undone, with two buttons. It looks and sounds like BsCommonDialog of the game, but that one needs
// four times as much memory of the layouts. The buttons belong to BsLeafMenu, as all others.
class LeafMenuMessage
{
public:
    LeafMenuMessage();

    // layout: the board (the bubble is over everything on it)
    void Setup(::Layout* layout);
    // file: that of the label
    void Open(const char* file, const Message& message);
    // The question of an entry with Confirm. The button for yes has the name of the entry: easier to understand than "OK".
    void OpenQuestion(const char* file, const Entry& entry);
    void Close();
    // call it in every frame from Open on, until it is away
    void Update();
    bool IsOpen() const { return m_IsOpen; }
    // the bubble pops up or goes away
    bool IsMoving() const { return m_Frame != GetEndFrame(); }

private:
    // the look of the kind, and it pops up
    void Show(Message::Kind kind, bool isQuestion);
    s32 GetEndFrame() const;
    void SetFrame(s32 frame);

    ::Layout* m_pLayout;
    LeafMenuSized<LeafMenuParagraph, 130> m_Text;
    LeafMenuSized<LeafMenuLabel, 30> m_Undo;
    LeafMenuSized<LeafMenuLabel, 12> m_Ok;
    LeafMenuSized<LeafMenuLabel, 12> m_No;
    LeafMenuSized<LeafMenuTicker, 20> m_Yes;
    s32 m_Frame; // 0: away
    bool m_IsOpen;
};
} // namespace menu
} // namespace leaf
