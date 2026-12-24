#pragma once

#include "types.h"
#include "leaf/dEntry.h"
#include "menu/dLeafMenuText.h"
#include "menu/dLeafMenuTicker.h"
#include "Other/dLayout.h"

namespace leaf {
namespace menu {
// One of the rows of the board: how an entry looks. On the left is its name, on the right what it is: a folder looks like
// one and has an arrow, a switch, a pencil and the value for what is entered, an arrow down for a choice, a button for a
// function. The values of a choice have a circle on the left instead. (The panes of the row are those with its number in
// assets/Layout/leaf_menu.json; the touch belongs to the buttons of BsLeafMenu.)
class LeafMenuRow
{
public:
    LeafMenuRow() : m_pLayout(NULL), m_Index(0), m_Width(0.0f) {}

    void Setup(::Layout* layout, s32 index);
    // all rows of a page: longer when there is no scroll bar
    void SetWidth(f32 width);
    // an entry; returns where the value starts on the board: a touch left of it means the name
    f32 ShowEntry(const Entry& entry);
    // a value of a choice: a circle, with a dot in the one the choice has
    void ShowChoiceValue(const Entry& choice, s32 value);
    // there is no line: the empty place, like in the pockets
    void SetEmpty(bool isEmpty);
    // the selected line is yellow
    void SetSelected(bool isSelected);
    // called in every frame: a long name runs while its line is selected; true: it has moved
    bool Update(bool isSelected) { return m_Name.Update(isSelected); }

private:
    // the pane of this row: format has the place of its number
    nw::lyt::Pane* FindPane(const char* format);
    void SetVisible(const char* format, bool isVisible);
    void SetX(const char* format, f32 x);
    void SetPillWidth(const char* format, f32 width);
    void SetPanelWidth(const char* format, f32 width, const char* parts);

    void ShowLook(bool isFolder, bool isChoiceValue);
    // what the line shows on the right; the others are hidden (KIND_FOLDER: nothing, a folder has its own look)
    void ShowControl(Entry::Kind kind);
    // the value into its control; the width it needs at the right end of the line
    f32 SetupValue(const Entry& entry);
    f32 SetupSwitch(const Entry& entry);

    ::Layout* m_pLayout;
    s32 m_Index;
    f32 m_Width;
    // (the letters that fit into the place)
    LeafMenuSized<LeafMenuTicker, 41> m_Name;
    LeafMenuSized<LeafMenuLabel, 10> m_Button;
    LeafMenuSized<LeafMenuLabel, 6> m_Switch;
    LeafMenuSized<LeafMenuLabel, 14> m_Input;   // beside the pencil
    LeafMenuSized<LeafMenuTicker, 20> m_Choice; // beside the arrow down
};
} // namespace menu
} // namespace leaf
