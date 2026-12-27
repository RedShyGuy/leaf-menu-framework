#pragma once

#include "types.h"
#include "menu/dBsLeafBoard.h"
#include "menu/dLeafMenuButton.h"
#include "menu/dLeafMenuText.h"

namespace leaf {
namespace menu {
// What the windows have in common in which the player moves a square through the place (BsLeafBuilder, BsLeafPainter): the upper
// screen shows the place, and the cursor keys move the square there. The other keys have a button with their sign, so both can
// be used. While the key of a button that can be held is down, every step of the square presses it again.
class BsLeafSquare : public BsLeafBoard
{
public:
    // why the window has ended
    enum Result
    {
        RESULT_CLOSE, // everything closes (also when the game has ended it)
        RESULT_BACK,  // back to the window before
        RESULT_PICK,  // (the builder) the catalog opens to pick another thing
    };

    virtual ~BsLeafSquare() {}

    virtual oml::framework::Result Initialize();
    virtual oml::framework::Result Finalize();
    virtual oml::framework::Result Calc();
    virtual oml::framework::Result Draw();

protected:
    static const s32 SIZE_NUM = 3;
    // The buttons all windows have. Those of a window follow, then those of the dialog.
    static const s32 BUTTON_SIZE = 0;
    static const s32 BUTTON_BACK = BUTTON_SIZE + SIZE_NUM;
    static const s32 BUTTON_SHARED_NUM = BUTTON_BACK + 1;

    // archive, layout: the board; size: what remembers the size of the square
    BsLeafSquare(LeafMenuButton* buttons, s32 buttonNum, const char* archive, const char* layout, s32* size);

    // --- what a window does

    // other files it needs, and what to do once its layout is there
    virtual game::LayoutFile::State ReadFiles();
    virtual void SetupWindow();
    // more pictures on the board (true: something has changed)
    virtual bool UpdatePictures();
    // the buttons behind BUTTON_SHARED_NUM
    virtual void SetupWindowButtons();
    virtual void Decide(s32 button);
    // the button is held and the square has moved
    virtual void Repeat(s32 button);
    // keys without a button of their own
    virtual void UpdateKeys();
    virtual void BeginPlace();
    virtual void EndPlace();
    virtual void UpdatePlace();
    virtual bool MovePlace(s32 x, s32 z);

    // --- for the windows

    // label: that of the button of the key, both together come to its middle
    void SetupKey(LeafMenuLabel* key, const char* pane, Symbol symbol, const LeafMenuLabel& label, const char* labelPane);
    // key: the Controller::Button that is held
    void Hold(s32 button, u32 key);
    void OpenDialog(const char* file, const Message& message, bool canUndo);
    void Close(Result result);
    s32 GetSize() const;

private:
    enum State
    {
        STATE_WAIT, // the map goes away
        STATE_IN,
        STATE_MOVE,
        STATE_MESSAGE,
        STATE_OUT,
        STATE_END,
    };

    void SetupButtons();
    void EnableButtons();
    // the cursor keys are for the square, or for the two buttons of a question
    void SetCursorKeys(bool isForButtons);
    void ShowSize(s32 index);
    void UpdateMove();
    // the square goes to the next unit
    void MoveSquare();
    void UpdateMessage();
    // the project shows nothing in the place any more
    void EndOnce();

protected:
    Result m_Result;

private:
    LeafMenuButton* m_pButtons;
    s32 m_ButtonNum;
    const char* m_pArchive;
    const char* m_pLayoutName;
    s32* m_pSizeIndex;
    LeafMenuSized<LeafMenuLabel, 8> m_Sizes[SIZE_NUM];
    LeafMenuSized<LeafMenuLabel, 1> m_SizeKey;
    State m_State;
    s32 m_HeldButton; // (LeafMenuCursor::BUTTON_NONE: none)
    u32 m_HeldKey;
    bool m_IsPlaceOpen;
};
} // namespace menu
} // namespace leaf
