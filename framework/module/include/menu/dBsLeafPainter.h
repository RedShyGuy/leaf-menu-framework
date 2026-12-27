#pragma once

#include "types.h"
#include "leaf/dPainter.h"
#include "menu/dBsLeafSquare.h"
#include "menu/dLeafMenuButton.h"
#include "menu/dLeafMenuText.h"

namespace leaf {
namespace menu {
// The window for painting the ground of a place (Painter): the square paints with the value that is on, or takes that of the
// ground. The value, the size and the place stay for the next window.
class BsLeafPainter : public BsLeafSquare
{
public:
    BsLeafPainter();
    virtual ~BsLeafPainter();

    // for the next windows
    static void SetEntry(const Entry& entry);
    static Result GetResult() { return s_Result; }

    static BsLeafPainter* s_pInstance; // the open window (NULL: none)

private:
    // (assets/Layout/leaf_paint.json)
    enum ButtonIndex
    {
        BUTTON_VALUE = BUTTON_SHARED_NUM,
        BUTTON_PAINT = BUTTON_VALUE + PAINT_VALUE_MAX,
        BUTTON_PICK,
        BUTTON_FILL,
        BUTTON_DIALOG,
        BUTTON_NUM = BUTTON_DIALOG + LeafMenuDialog::BUTTON_NUM,
    };

    virtual void SetupWindow();
    virtual void SetupWindowButtons();
    virtual void Decide(s32 button);
    virtual void Repeat(s32 button);
    virtual void UpdateKeys();
    virtual void BeginPlace();
    virtual void EndPlace();
    virtual void UpdatePlace();
    virtual bool MovePlace(s32 x, s32 z);

    static const Painter& GetPainter() { return *s_pEntry->painter; }
    void SetupValues();
    void ShowValue(s32 value);
    void Pick();
    static Message Fill();

    LeafMenuButton m_Buttons[BUTTON_NUM];
    LeafMenuSized<LeafMenuLabel, 32> m_Name;
    LeafMenuSized<LeafMenuLabel, 20> m_Paint;
    LeafMenuSized<LeafMenuLabel, 20> m_Pick;
    LeafMenuSized<LeafMenuLabel, 24> m_Fill;
    LeafMenuSized<LeafMenuLabel, 1> m_ValueKey;
    LeafMenuSized<LeafMenuLabel, 1> m_PaintKey;
    LeafMenuSized<LeafMenuLabel, 1> m_PickKey;

    static const Entry* s_pEntry;
    static s32 s_Value;
    static s32 s_SizeIndex;
    static Result s_Result;
};
} // namespace menu
} // namespace leaf
