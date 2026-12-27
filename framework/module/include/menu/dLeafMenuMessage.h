#pragma once

#include "types.h"
#include "leaf/dEntry.h"
#include "menu/dLeafMenuParagraph.h"
#include "menu/dLeafMenuText.h"
#include "menu/dLeafMenuTicker.h"
#include "Other/dLayout.h"

namespace leaf {
namespace menu {
// The bubble in which the menu speaks to the player: a message with an OK button (leaf/dEntry.h), or a question with two
// buttons. It looks and sounds like BsCommonDialog of the game, but that one needs
// four times as much memory of the layouts. The buttons belong to BsLeafMenu, as all others.
class LeafMenuMessage
{
public:
    // a message of the framework itself, with the labels of MESSAGE_FILE
    struct Page
    {
        Message::Kind kind;        // (only the look)
        script::IWord* text;       // (with its rubies; it is changed)
        f32 textY;
        s32 lineMax;
        const char* okLabel; // NULL: noLabel and yesLabel
        const char* noLabel;
        const char* yesLabel;
    };

    LeafMenuMessage();

    // layout: the board (the bubble is over everything on it)
    void Setup(::Layout* layout);
    // a message or a question; file: that of the labels, canUndo: false: a line says that it cannot be undone
    void Open(const char* file, const Message& message, bool canUndo);
    void Open(const Page& page);
    void Close();
    // call it in every frame from Open on, until it is away
    void Update();
    bool IsOpen() const { return m_IsOpen; }
    // the bubble pops up or goes away
    bool IsMoving() const { return m_Frame != GetEndFrame(); }

private:
    // the look of the kind, and it pops up
    void Show(Message::Kind kind);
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
