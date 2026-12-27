#include "menu/dBsLeafPainter.h"

#include "Bs/dBsMenuMgr.h"
#include "dRomFile.h"
#include "leaf/dPlugin.h"
#include "menu/dLeafMenuLabel.h"
#include "menu/dLeafMenuPane.h"
#include "nw/lyt/lyt_TextBox.h"
#include "Other/dController.h"
#include "sead/seadFixedSafeString.h"
#include "Sound/dSoundLabel.h"
#include "Sound/dSoundMgr.h"

namespace leaf {
namespace menu {
namespace {
const char* const LAYOUT_ARCHIVE = LEAF_ROM_FILE("Layout/leaf/leaf_paint.arc");
const char* const LAYOUT_NAME = "leaf_paint.bclyt";

typedef sead::FixedSafeString<17> PaneName;
} // namespace

BsLeafPainter* BsLeafPainter::s_pInstance = NULL;
const Entry* BsLeafPainter::s_pEntry = NULL;
s32 BsLeafPainter::s_Value = 0;
s32 BsLeafPainter::s_SizeIndex = 0;
BsLeafSquare::Result BsLeafPainter::s_Result;

BsLeafPainter::BsLeafPainter() : BsLeafSquare(m_Buttons, BUTTON_NUM, LAYOUT_ARCHIVE, LAYOUT_NAME, &s_SizeIndex)
{
    s_pInstance = this;
}

BsLeafPainter::~BsLeafPainter()
{
    s_Result = m_Result;
    s_pInstance = NULL;
}

void BsLeafPainter::SetEntry(const Entry& entry)
{
    if (s_pEntry != &entry) {
        s_Value = 0;
    }
    s_pEntry = &entry;
}

void BsLeafPainter::BeginPlace()
{
    GetPainter().begin();
}

void BsLeafPainter::EndPlace()
{
    GetPainter().end();
}

void BsLeafPainter::UpdatePlace()
{
    GetPainter().update(GetSize());
}

bool BsLeafPainter::MovePlace(s32 x, s32 z)
{
    return GetPainter().move(x, z);
}

void BsLeafPainter::SetupWindow()
{
    SetPlate(GetPlugin().messageFile, s_pEntry->label);
    m_Name.Setup(m_Layout.FindTextBox("T_name"));
    m_ValueKey.Setup(m_Layout.FindTextBox("T_val_key"));
    m_ValueKey.SetSymbol(SYMBOL_KEY_L);
    m_Paint.Setup(m_Layout.FindTextBox("T_paint"));
    m_Paint.Set(MESSAGE_FILE, LABEL_PAINT);
    SetupKey(&m_PaintKey, "T_paint_key", SYMBOL_KEY_A, m_Paint, "T_paint");
    m_Pick.Setup(m_Layout.FindTextBox("T_pick"));
    m_Pick.Set(MESSAGE_FILE, LABEL_COPY);
    SetupKey(&m_PickKey, "T_pick_key", SYMBOL_KEY_Y, m_Pick, "T_pick");
    m_Fill.Setup(m_Layout.FindTextBox("T_fill"));
    if (GetPainter().fill != NULL) {
        m_Fill.Set(GetPlugin().messageFile, GetPainter().fillLabel);
    }
    SetupValues();
    ShowValue(s_Value);
}

void BsLeafPainter::SetupValues()
{
    PaneName name;
    for (s32 i = 0; i < GetPainter().valueNum; i++) {
        const PaintValue& value = GetPainter().values[i];
        name.format("N_val_off_%02d", i);
        pane::SetPanelColor(m_Layout, name.getCString(), value.top, value.bottom);
        name.format("N_val_on_%02d", i);
        pane::SetPanelColor(m_Layout, name.getCString(), value.top, value.bottom);
    }
}

void BsLeafPainter::SetupWindowButtons()
{
    PaneName hit, root;
    for (s32 i = 0; i < PAINT_VALUE_MAX; i++) {
        hit.format("B_val_%02d", i);
        root.format("N_val_%02d", i);
        m_Buttons[BUTTON_VALUE + i].Setup(&m_Layout, hit.getCString(), root.getCString(), NULL, BUTTON_VALUE + i, 0, SE_SYS_DECIDE);
        m_Buttons[BUTTON_VALUE + i].SetShown(i < GetPainter().valueNum);
    }
    m_Buttons[BUTTON_PAINT].Setup(&m_Layout, "B_paint", "N_paint", "P_paint_sel", BUTTON_PAINT, BsMenuMgr::INPUT_A, SE_SYS_DECIDE);
    m_Buttons[BUTTON_PICK].Setup(&m_Layout, "B_pick", "N_pick", "P_pick_sel", BUTTON_PICK, BsMenuMgr::INPUT_Y, SE_SYS_DECIDE);
    m_Buttons[BUTTON_FILL].Setup(&m_Layout, "B_fill", "N_fill", "P_fill_sel", BUTTON_FILL, 0, SE_SYS_DECIDE);
    m_Buttons[BUTTON_FILL].SetShown(GetPainter().fill != NULL);
    for (s32 i = BUTTON_VALUE; i <= BUTTON_PICK; i++) {
        // (so one can be pressed right after the other)
        m_Buttons[i].SetImmediate(true);
    }
    // (their sound tells whether it has worked)
    m_Buttons[BUTTON_PAINT].SetOkSoundEnabled(false);
    m_Buttons[BUTTON_PICK].SetOkSoundEnabled(false);
}

void BsLeafPainter::ShowValue(s32 value)
{
    s_Value = value;
    m_Name.Set(GetPlugin().messageFile, GetPainter().values[value].label);
    PaneName name;
    for (s32 i = 0; i < GetPainter().valueNum; i++) {
        name.format("N_val_seloff_%02d", i);
        SetVisible(name.getCString(), i != value);
        name.format("N_val_selon_%02d", i);
        SetVisible(name.getCString(), i == value);
    }
    m_Layout.m_IsAnimationChanged = 1;
}

void BsLeafPainter::UpdateKeys()
{
    if (BsMenuMgr::s_pInstance->IsPressed(BsMenuMgr::INPUT_L)) {
        SoundMgr::PlaySound(SE_SYS_DECIDE, 0.0f);
        ShowValue((s_Value + 1) % GetPainter().valueNum);
    }
}

void BsLeafPainter::Decide(s32 button)
{
    if (button == BUTTON_PAINT) {
        Hold(button, Controller::A);
        SoundMgr::PlaySound(GetPainter().paint(s_Value, GetSize()) ? SE_SYS_DECIDE : SE_SYS_ERROR, 0.0f);
    } else if (button == BUTTON_PICK) {
        Pick();
    } else if (button == BUTTON_FILL) {
        const Painter& painter = GetPainter();
        OpenDialog(GetPlugin().messageFile, Question(painter.fillConfirmLabel, painter.fillYesLabel, Fill), false);
    } else {
        ShowValue(button - BUTTON_VALUE);
    }
}

void BsLeafPainter::Repeat(s32)
{
    GetPainter().paint(s_Value, GetSize());
}

void BsLeafPainter::Pick()
{
    const s32 value = GetPainter().pick();
    if (value == PAINT_NONE) {
        SoundMgr::PlaySound(SE_SYS_ERROR, 0.0f);
        return;
    }
    SoundMgr::PlaySound(SE_SYS_DECIDE, 0.0f);
    ShowValue(value);
}

Message BsLeafPainter::Fill()
{
    GetPainter().fill(s_Value);
    return NULL;
}
} // namespace menu
} // namespace leaf
