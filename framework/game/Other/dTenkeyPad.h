#pragma once

#include "types.h"
#include "Button/dButtonActionControl.h"
#include "Button/dButtonActionNode.h"
#include "Other/dLayout.h"
#include "script/dRenderGarden.h"
#include "ssys/ma/lyt/dAnimation.h"
#include "ssys/ma/lyt/dArcResAccReader.h"
#include "state/dBase.h"
#include "state/dMode.h"

namespace nw::lyt {
class Pane;
} // namespace nw::lyt

// The number pad of the menus (Layout/common/nmbr_key.arc; the ATM, BsMenuNumberInput): the digits 0-9, C (clear) and B
// (back, only while there are digits); a value up to m_Max, or a number of digits up to m_DigitMax, and the digits are
// spoken (a PIN all with the same sound). Class name from the RTTI, the state names from the table, all.
class TenkeyPad : public ::state::Mode<TenkeyPad>
{
public:
    static const s32 BUTTON_NUM = 12;
    // the buttons after the digits 0-9
    static const s32 BUTTON_CLEAR = 10;

    // (inline in the owners)
    TenkeyPad()
        : m_pBackPane(NULL), m_Mode(0), m_IsSecret(false), m_IsDigitMode(false), m_IsFirstInput(false), m_IsDisabled(false),
          m_Max(0), m_Value(0), m_DigitNum(0), m_DigitMax(0)
    {
    }
    virtual ~TenkeyPad();
    // no input any more
    void Disable();
    void Draw();
    // the layout, the texts of the buttons and the state machine
    bool Setup();
    bool Finalize();
    // the hand cursor follows the menus, the buttons and the state machine
    void Update();
    bool ReadArchive();
    // the pad comes in (while it waits) / goes out (while it waits or chooses)
    void StartIn();
    void StartOut();
    // the pad is coming in or going out (copy in the common area)
    bool IsBusy() const
    {
        return (GetState() == &TenkeyPad::State_Out) | (GetState() == &TenkeyPad::State_In);
    }

private:
    void State_In();
    void State_Out();

public:
    ssys::ma::lyt::ArcResAccReader m_Reader;      // 0x024 Layout/common/nmbr_key.arc
    ::Layout m_Layout;                            // 0x26C nmbr_key
    ssys::ma::lyt::Animation m_InAnim;            // 0x3B8 nmbr_key_in
    ssys::ma::lyt::Animation m_OutAnim;           // 0x3E0 nmbr_key_out
    nw::lyt::Pane* m_pBackPane;                   // 0x408 N_nmBtn_B
    u8 m_Mode;                                    // 0x40C Mode
    bool m_IsSecret;                              // 0x40D the digits all speak the same sound (158; the PIN)
    bool m_IsDigitMode;                           // 0x40E see SetDigitMode
    bool m_IsFirstInput;                          // 0x40F the next digit replaces the value
    bool m_IsDisabled;                            // 0x410
    u8 _padding411[7];                            // 0x411
    u64 m_Max;                                    // 0x418
    u64 m_Value;                                  // 0x420
    s8 m_DigitNum;                                // 0x428
    s8 m_DigitMax;                                // 0x429
    u8 _padding42A[2];                            // 0x42A
    script::RenderGarden m_Texts[BUTTON_NUM];     // 0x42C T_btn_nn
    ButtonActionControl m_Control;                // 0xD5C
    ButtonActionNode m_Buttons[BUTTON_NUM];       // 0xE40
};
ASSERT_SIZE(TenkeyPad, 0x18C0);
