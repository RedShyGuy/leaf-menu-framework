#include "menu/dLeafMenuRow.h"

#include "leaf/dPlugin.h"
#include "menu/dLeafMenuButton.h"
#include "menu/dLeafMenuEntry.h"
#include "menu/dLeafMenuLabel.h"
#include "menu/dLeafMenuPane.h"
#include "nw/lyt/lyt_Pane.h"
#include "script/dWordFix.h"
#include "sead/seadFixedSafeString.h"

namespace leaf {
namespace menu {
namespace {
// the left end of the rows on the board
const f32 ROW_LEFT = -144.0f;
// Inside of a row, from its ends: the name starts at the left and has the room up to its value.
const f32 NAME_LEFT = 12.0f;
const f32 NAME_SPACE = 4.0f;
const f32 BUTTON_RIGHT = 2.0f;
const f32 BUTTON_WIDTH = 62.0f;
const f32 SWITCH_RIGHT = 3.0f;
const f32 SWITCH_WIDTH = 58.0f;
const f32 SWITCH_TEXT_X = 10.0f; // (beside the knob: on the left when it is on)
const f32 PENCIL_X = 16.5f;
const f32 INPUT_RIGHT = 34.0f; // the end of the value beside the pencil
const f32 CHOICE_TEXT_X = -17.5f; // (from the arrow down)
const f32 CHOICE_TEXT_WIDTH = 92.0f;
const f32 RADIO_X = 20.0f;
const f32 RADIO_NAME_LEFT = 36.0f;
const f32 RADIO_NAME_RIGHT = 8.0f;
const f32 ARROW_LEFT = 29.0f;
const f32 ARROW_X = 17.0f;
// a touch this much beside the value still means the value
const f32 VALUE_TOUCH_SPACE = 8.0f;
// The parts of a folder: the middle of its tab from the left end, how much smaller the paper is, and how much lower its
// name (the tab needs room above).
const f32 FOLDER_TAB_X = 42.0f;
const f32 FOLDER_PAPER_BORDER = 16.0f;
const f32 FOLDER_NAME_Y = -4.0f;

typedef sead::FixedSafeString<17> PaneName;
} // namespace

nw::lyt::Pane* LeafMenuRow::FindPane(const char* format)
{
    PaneName name;
    name.format(format, m_Index);
    return m_pLayout->FindPane(name.getCString());
}

void LeafMenuRow::SetVisible(const char* format, bool isVisible)
{
    PaneName name;
    name.format(format, m_Index);
    pane::SetVisible(*m_pLayout, name.getCString(), isVisible);
}

void LeafMenuRow::SetX(const char* format, f32 x)
{
    nw::lyt::Pane* pane = FindPane(format);
    pane->SetTranslate(nn::math::VEC3(x, pane->m_Translate.y, 0.0f));
}

void LeafMenuRow::SetPillWidth(const char* format, f32 width)
{
    PaneName name;
    name.format(format, m_Index);
    pane::SetPillWidth(*m_pLayout, name.getCString(), width);
}

void LeafMenuRow::SetPanelWidth(const char* format, f32 width, const char* parts)
{
    PaneName name;
    name.format(format, m_Index);
    pane::SetPanelWidth(*m_pLayout, name.getCString(), width, parts);
}

void LeafMenuRow::Setup(::Layout* layout, s32 index)
{
    m_pLayout = layout;
    m_Index = index;
    PaneName name;
    name.format("T_row_%02d", index);
    m_Name.Setup(layout->FindTextBox(name.getCString()));
    name.format("T_val_%02d", index);
    m_Button.Setup(layout->FindTextBox(name.getCString()));
    name.format("T_sw_%02d", index);
    m_Switch.Setup(layout->FindTextBox(name.getCString()));
    name.format("T_edit_%02d", index);
    m_Input.Setup(layout->FindTextBox(name.getCString()));
    name.format("T_choice_%02d", index);
    m_Choice.Setup(layout->FindTextBox(name.getCString()));
}

void LeafMenuRow::SetWidth(f32 width)
{
    if (width == m_Width) {
        return;
    }
    m_Width = width;
    const f32 right = width * 0.5f;
    const char* const places[] = {"N_row_%02d", "N_hole_%02d", "N_openhole_%02d"};
    for (const char* place : places) {
        SetX(place, ROW_LEFT + right);
    }
    const char* const pills[] = {"N_hole_%02d", "N_openhole_%02d", "N_rowsh_%02d", "N_rowbg_%02d", "N_rowsel_%02d"};
    for (const char* pill : pills) {
        SetPillWidth(pill, width);
    }
    SetPanelWidth("N_fshade_%02d", width, "CB");
    SetPanelWidth("N_fcard_%02d", width, "TC");
    SetPanelWidth("N_fcards_%02d", width, "TC");
    SetPanelWidth("N_ffront_%02d", width, "TCB");
    SetPanelWidth("N_ffronts_%02d", width, "TCB");
    FindPane("P_fpaper_%02d")->m_Size.width = width - FOLDER_PAPER_BORDER;
    FindPane("B_row_%02d")->m_Size.width = width;
    SetX("N_ftab_%02d", FOLDER_TAB_X - right);
    SetX("N_ftabs_%02d", FOLDER_TAB_X - right);
    SetX("N_radio_%02d", RADIO_X - right);
    SetX("P_arrow_%02d", right - ARROW_X);
    SetX("N_val_%02d", right - BUTTON_RIGHT - BUTTON_WIDTH * 0.5f);
    SetX("N_switch_%02d", right - SWITCH_RIGHT - SWITCH_WIDTH * 0.5f);
    SetX("N_edit_%02d", right - PENCIL_X);
}

void LeafMenuRow::SetEmpty(bool isEmpty)
{
    // (an empty place would look out behind a folder)
    SetVisible("N_hole_%02d", isEmpty);
    SetVisible("N_openhole_%02d", isEmpty);
}

void LeafMenuRow::SetSelected(bool isSelected)
{
    const char* const selected[] = {"N_rowsel_%02d", "N_fbacks_%02d", "N_ffronts_%02d"};
    for (const char* pane : selected) {
        SetVisible(pane, isSelected);
    }
    const char* const normal[] = {"N_rowbg_%02d", "N_fback_%02d", "N_ffront_%02d"};
    for (const char* pane : normal) {
        SetVisible(pane, !isSelected);
    }
}

void LeafMenuRow::ShowLook(bool isFolder, bool isChoiceValue)
{
    SetVisible("N_folder_%02d", isFolder);
    SetVisible("N_line_%02d", !isFolder);
    SetVisible("N_radio_%02d", isChoiceValue);
    FindPane("N_name_%02d")->SetTranslate(nn::math::VEC3(0.0f, isFolder ? FOLDER_NAME_Y : 0.0f, 0.0f));
}

void LeafMenuRow::ShowControl(Entry::Kind kind)
{
    const bool isChoice = kind == Entry::KIND_CHOICE;
    const bool isInput = kind == Entry::KIND_NUMBER || kind == Entry::KIND_TEXT;
    SetVisible("N_switch_%02d", kind == Entry::KIND_SWITCH);
    SetVisible("N_val_%02d", kind == Entry::KIND_BUTTON || kind == Entry::KIND_CATALOG || kind == Entry::KIND_PAINTER);
    SetVisible("N_edit_%02d", isInput || isChoice);
    SetVisible("P_editpen_%02d", isInput);
    SetVisible("T_edit_%02d", isInput);
    SetVisible("P_editlist_%02d", isChoice);
    SetVisible("T_choice_%02d", isChoice);
}

f32 LeafMenuRow::ShowEntry(const Entry& entry)
{
    const bool isFolder = entry.kind == Entry::KIND_FOLDER;
    ShowLook(isFolder, false);
    ShowControl(entry.kind);
    const f32 valueWidth = SetupValue(entry);
    m_Name.Set(GetPlugin().messageFile, entry.label, NAME_LEFT - m_Width * 0.5f,
               m_Width - NAME_LEFT - NAME_SPACE - valueWidth);
    // (a touch opens a folder everywhere)
    return isFolder ? LeafMenuButton::OK_EVERYWHERE : ROW_LEFT + m_Width - valueWidth - VALUE_TOUCH_SPACE;
}

void LeafMenuRow::ShowChoiceValue(const Entry& choice, s32 value)
{
    ShowLook(false, true);
    ShowControl(Entry::KIND_FOLDER);
    SetVisible("P_radiodot_%02d", value == entry::GetChoice(choice));
    m_Name.Set(GetPlugin().messageFile, choice.valueLabels[value], RADIO_NAME_LEFT - m_Width * 0.5f,
               m_Width - RADIO_NAME_LEFT - RADIO_NAME_RIGHT);
}

f32 LeafMenuRow::SetupValue(const Entry& entry)
{
    switch (entry.kind) {
    case Entry::KIND_SWITCH:
        return SetupSwitch(entry);
    case Entry::KIND_CHOICE: {
        const s32 value = entry::GetChoice(entry);
        // (without a value: no text)
        m_Choice.Set(GetPlugin().messageFile, value != CHOICE_NONE ? entry.valueLabels[value] : "", CHOICE_TEXT_X,
                     CHOICE_TEXT_WIDTH);
        return INPUT_RIGHT + m_Choice.GetWidth();
    }
    case Entry::KIND_NUMBER:
        m_Input.SetNumber(entry::GetValue(entry));
        return INPUT_RIGHT + m_Input.GetWidth();
    case Entry::KIND_TEXT: {
        script::WordFix<TEXT_SIZE_MAX> text;
        entry::GetText(entry, &text);
        m_Input.SetLongWord(&text);
        return INPUT_RIGHT + m_Input.GetWidth();
    }
    case Entry::KIND_BUTTON:
        if (entry.verbLabel != NULL) {
            m_Button.Set(GetPlugin().messageFile, entry.verbLabel);
        } else {
            m_Button.Set(MESSAGE_FILE, LABEL_START);
        }
        return BUTTON_RIGHT + BUTTON_WIDTH;
    case Entry::KIND_CATALOG:
    case Entry::KIND_PAINTER:
        m_Button.Set(MESSAGE_FILE, LABEL_OPEN);
        return BUTTON_RIGHT + BUTTON_WIDTH;
    case Entry::KIND_FOLDER:
        break;
    }
    return ARROW_LEFT;
}

f32 LeafMenuRow::SetupSwitch(const Entry& entry)
{
    const bool isOn = entry::GetValue(entry) != 0;
    SetVisible("N_swon_%02d", isOn);
    SetVisible("N_swoff_%02d", !isOn);
    SetX("T_sw_%02d", isOn ? -SWITCH_TEXT_X : SWITCH_TEXT_X);
    m_Switch.Set(MESSAGE_FILE, isOn ? LABEL_ON : LABEL_OFF);
    return SWITCH_RIGHT + SWITCH_WIDTH;
}
} // namespace menu
} // namespace leaf
