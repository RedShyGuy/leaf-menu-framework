#include "menu/dBsLeafBuilder.h"

#include "Bs/dBsMenuMgr.h"
#include "dRomFile.h"
#include "menu/dBsLeafCatalog.h"
#include "menu/dLeafMenuEntry.h"
#include "menu/dLeafMenuLabel.h"
#include "nw/lyt/lyt_Pane.h"
#include "nw/lyt/lyt_TextBox.h"
#include "Other/dController.h"
#include "script/dWordFix.h"
#include "Sound/dSoundLabel.h"
#include "Sound/dSoundMgr.h"

namespace leaf {
namespace menu {
namespace {
const char* const LAYOUT_ARCHIVE = LEAF_ROM_FILE("Layout/leaf/leaf_build.arc");
const char* const LAYOUT_NAME = "leaf_build.bclyt";

const f32 SWITCH_TEXT_X = 9.0f; // (beside the knob: on the left when it is on)
} // namespace

BsLeafBuilder* BsLeafBuilder::s_pInstance = NULL;
const Entry* BsLeafBuilder::s_pEntry = NULL;
u16 BsLeafBuilder::s_Item = CATALOG_GAP;
s32 BsLeafBuilder::s_SizeIndex = 0;
bool BsLeafBuilder::s_IsReplacing = false;
BsLeafSquare::Result BsLeafBuilder::s_Result;

BsLeafBuilder::BsLeafBuilder()
    : BsLeafSquare(m_Buttons, BUTTON_NUM, LAYOUT_ARCHIVE, LAYOUT_NAME, &s_SizeIndex), m_Pictures(&m_PicturePlace, 1)
{
    s_pInstance = this;
}

BsLeafBuilder::~BsLeafBuilder()
{
    s_Result = m_Result;
    s_pInstance = NULL;
}

void BsLeafBuilder::SetEntry(const Entry& entry, u16 item)
{
    if (s_pEntry != &entry || item != CATALOG_GAP) {
        s_Item = item;
    }
    s_pEntry = &entry;
}

u16 BsLeafBuilder::GetFirstItem() const
{
    return m_Favorites.GetNum() > 0 ? m_Favorites.Get(0) : s_pEntry->catalog->groups[0].items[0];
}

game::LayoutFile::State BsLeafBuilder::ReadFiles()
{
    return m_Pictures.Read(*s_pEntry);
}

bool BsLeafBuilder::UpdatePictures()
{
    return m_Pictures.Update();
}

void BsLeafBuilder::BeginPlace()
{
    GetBuilder().begin(BsLeafCatalog::IsPicking());
}

void BsLeafBuilder::EndPlace()
{
    GetBuilder().end();
}

void BsLeafBuilder::UpdatePlace()
{
    GetBuilder().update(s_Item, GetSize(), s_IsReplacing);
}

bool BsLeafBuilder::MovePlace(s32 x, s32 z)
{
    return GetBuilder().move(x, z);
}

void BsLeafBuilder::SetupWindow()
{
    m_Favorites.Open(*s_pEntry);
    SetPlate(MESSAGE_FILE, LABEL_BUILD);
    m_Pictures.SetPlace(0, m_Layout.FindPane("P_pic"), m_Layout.FindPane("P_add"));
    m_Name.Setup(m_Layout.FindTextBox("T_name"));
    m_Switch.Setup(m_Layout.FindTextBox("T_repsw"));
    m_Replace.Setup(m_Layout.FindTextBox("T_replace"));
    m_Replace.Set(MESSAGE_FILE, LABEL_REPLACE);

    static const struct
    {
        const char* pane;
        const char* label;
        const char* keyPane;
        Symbol key;
    } KEYS[KEY_NUM] = {
        {"T_next", LABEL_NEXT_FAVORITE, "T_next_key", SYMBOL_KEY_L},
        {"T_place", LABEL_PLACE, "T_place_key", SYMBOL_KEY_A},
        {"T_copy", LABEL_COPY, "T_copy_key", SYMBOL_KEY_Y},
        {"T_remove", LABEL_REMOVE, "T_remove_key", SYMBOL_KEY_X},
    };
    for (s32 i = 0; i < KEY_NUM; i++) {
        m_Labels[i].Setup(m_Layout.FindTextBox(KEYS[i].pane));
        m_Labels[i].Set(MESSAGE_FILE, KEYS[i].label);
        SetupKey(&m_Keys[i], KEYS[i].keyPane, KEYS[i].key, m_Labels[i], KEYS[i].pane);
    }
    ShowItem(s_Item != CATALOG_GAP ? s_Item : GetFirstItem());
    ShowReplacing(s_IsReplacing);
}

void BsLeafBuilder::SetupWindowButtons()
{
    m_Buttons[BUTTON_NEXT].Setup(&m_Layout, "B_next", "N_next", "P_next_sel", BUTTON_NEXT, BsMenuMgr::INPUT_L, SE_SYS_DECIDE);
    m_Buttons[BUTTON_PLACE].Setup(&m_Layout, "B_place", "N_place", "P_place_sel", BUTTON_PLACE, BsMenuMgr::INPUT_A, SE_SYS_DECIDE);
    m_Buttons[BUTTON_COPY].Setup(&m_Layout, "B_copy", "N_copy", "P_copy_sel", BUTTON_COPY, BsMenuMgr::INPUT_Y, SE_SYS_DECIDE);
    m_Buttons[BUTTON_REMOVE].Setup(&m_Layout, "B_remove", "N_remove", "P_remove_sel", BUTTON_REMOVE, BsMenuMgr::INPUT_X,
                                   SE_SYS_DECIDE);
    m_Buttons[BUTTON_REPLACE].Setup(&m_Layout, "B_replace", "N_replace", "P_replace_sel", BUTTON_REPLACE, 0, SE_SYS_DECIDE);
    m_Buttons[BUTTON_ITEM].Setup(&m_Layout, "B_item", "N_item", NULL, BUTTON_ITEM, 0, SE_SYS_DECIDE);
    for (s32 i = BUTTON_NEXT; i <= BUTTON_REPLACE; i++) {
        // (so one can be pressed right after the other)
        m_Buttons[i].SetImmediate(true);
    }
    // (their sound tells whether it has worked)
    m_Buttons[BUTTON_PLACE].SetOkSoundEnabled(false);
    m_Buttons[BUTTON_COPY].SetOkSoundEnabled(false);
    m_Buttons[BUTTON_REMOVE].SetOkSoundEnabled(false);
}

void BsLeafBuilder::ShowItem(u16 item)
{
    s_Item = item;
    script::WordFix<entry::CATALOG_NAME_LENGTH> name;
    entry::ReadCatalogName(&name, *s_pEntry->catalog, item);
    m_Name.SetLongWord(&name);
    m_Pictures.Show(0, s_pEntry->catalog->getPicture(item));
    m_Layout.m_IsAnimationChanged = 1;
}

void BsLeafBuilder::ShowReplacing(bool isReplacing)
{
    s_IsReplacing = isReplacing;
    SetVisible("N_repon", isReplacing);
    SetVisible("N_repoff", !isReplacing);
    nw::lyt::Pane* text = m_Layout.FindPane("T_repsw");
    text->SetTranslate(nn::math::VEC3(isReplacing ? -SWITCH_TEXT_X : SWITCH_TEXT_X, text->m_Translate.y, 0.0f));
    m_Switch.Set(MESSAGE_FILE, isReplacing ? LABEL_ON : LABEL_OFF);
    m_Layout.m_IsAnimationChanged = 1;
}

void BsLeafBuilder::Decide(s32 button)
{
    if (button == BUTTON_ITEM) {
        Close(RESULT_PICK);
    } else if (button == BUTTON_REPLACE) {
        ShowReplacing(!s_IsReplacing);
    } else if (button == BUTTON_NEXT) {
        OpenNextFavorite();
    } else if (button == BUTTON_COPY) {
        Copy();
    } else if (button == BUTTON_PLACE || button == BUTTON_REMOVE) {
        Hold(button, button == BUTTON_PLACE ? Controller::A : Controller::X);
        if (!(button == BUTTON_PLACE ? Place() : Remove())) {
            SoundMgr::PlaySound(SE_SYS_ERROR, 0.0f);
        }
    }
}

void BsLeafBuilder::Repeat(s32 button)
{
    if (button == BUTTON_PLACE) {
        Place();
    } else {
        Remove();
    }
}

bool BsLeafBuilder::Place()
{
    // (what comes into the place has a sound of its own)
    return GetBuilder().place(s_Item, GetSize(), s_IsReplacing);
}

bool BsLeafBuilder::Remove()
{
    // (without a sound: that it is gone can be seen)
    return GetBuilder().remove(GetSize());
}

void BsLeafBuilder::Copy()
{
    const u16 item = GetBuilder().copy();
    if (item == CATALOG_GAP) {
        SoundMgr::PlaySound(SE_SYS_ERROR, 0.0f);
        return;
    }
    SoundMgr::PlaySound(SE_SYS_DECIDE, 0.0f);
    ShowItem(item);
}

void BsLeafBuilder::OpenNextFavorite()
{
    const s32 num = m_Favorites.GetNum();
    if (num == 0) {
        OpenDialog(MESSAGE_FILE, Info(LABEL_FAVORITES_NONE), true);
        return;
    }
    // (the first one after a thing that is no favorite)
    s32 next = 0;
    for (s32 i = 0; i < num; i++) {
        if (m_Favorites.Get(i) == s_Item) {
            next = (i + 1) % num;
        }
    }
    ShowItem(m_Favorites.Get(next));
}
} // namespace menu
} // namespace leaf
