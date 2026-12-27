#include "menu/dBsLeafSquare.h"

#include "Bs/dBsMenuMgr.h"
#include "dDiagnose.h"
#include "leaf/dPlugin.h"
#include "menu/dLeafMenuEntry.h"
#include "menu/dLeafMenuInput.h"
#include "menu/dLeafMenuLabel.h"
#include "nw/lyt/lyt_Pane.h"
#include "nw/lyt/lyt_TextBox.h"
#include "sead/seadFixedSafeString.h"
#include "sead/seadHeap.h"
#include "sead/seadHeapMgr.h"
#include "Sound/dSoundLabel.h"
#include "Sound/dSoundMgr.h"
#include "ssys/ma/dAllocator.h"
#include "ssys/ma/lyt/dLayoutMgr.h"
#include "ssys/ma/lyt/lyt_Api.h"

namespace leaf {
namespace menu {
namespace {
const s32 SIZES[] = {1, 3, 5};
const char* const SIZE_LABELS[] = {LABEL_BUILD_SIZE_1, LABEL_BUILD_SIZE_3, LABEL_BUILD_SIZE_5};

typedef sead::FixedSafeString<17> PaneName;

const f32 KEY_GAP = 4.0f;
} // namespace

BsLeafSquare::BsLeafSquare(LeafMenuButton* buttons, s32 buttonNum, const char* archive, const char* layout, s32* size)
    : BsLeafBoard(buttons, buttonNum), m_Result(RESULT_CLOSE), m_pButtons(buttons), m_ButtonNum(buttonNum),
      m_pArchive(archive), m_pLayoutName(layout), m_pSizeIndex(size), m_State(STATE_WAIT),
      m_HeldButton(LeafMenuCursor::BUTTON_NONE), m_HeldKey(0), m_IsPlaceOpen(false)
{
}

game::LayoutFile::State BsLeafSquare::ReadFiles()
{
    return game::LayoutFile::STATE_READY;
}
void BsLeafSquare::SetupWindow() {}
bool BsLeafSquare::UpdatePictures()
{
    return false;
}
void BsLeafSquare::SetupWindowButtons() {}
void BsLeafSquare::Decide(s32) {}
void BsLeafSquare::Repeat(s32) {}
void BsLeafSquare::UpdateKeys() {}
void BsLeafSquare::BeginPlace() {}
void BsLeafSquare::EndPlace() {}
void BsLeafSquare::UpdatePlace() {}
bool BsLeafSquare::MovePlace(s32, s32)
{
    return false;
}

oml::framework::Result BsLeafSquare::Initialize()
{
    // (the heap of the menus, as BsMenuMgr::UpdateRequest)
    sead::ScopedCurrentHeapSetter setter(ssys::ma::lyt::GetAllocator()->m_pHeap);
    const game::LayoutFile::State state = ReadBoard(m_pArchive);
    const game::LayoutFile::State fileState = ReadFiles();
    if (state == game::LayoutFile::STATE_LOADING || fileState == game::LayoutFile::STATE_LOADING) {
        return oml::framework::RESULT_RETRY;
    }
    if (state == game::LayoutFile::STATE_ERROR || fileState == game::LayoutFile::STATE_ERROR || !BuildBoard(m_pLayoutName)) {
        // (the window ends at once)
        Diagnose(DIAGNOSE_LAYOUT);
        m_State = STATE_END;
        return oml::framework::RESULT_SUCCESS;
    }
    if (!m_File.FreeTextureArchives()) {
        return oml::framework::RESULT_RETRY;
    }
    SetupBoard();
    SetBackLabel(LABEL_BACK, true);
    PaneName name;
    for (s32 i = 0; i < SIZE_NUM; i++) {
        name.format("T_size_%02d", i);
        m_Sizes[i].Setup(m_Layout.FindTextBox(name.getCString()));
        m_Sizes[i].Set(MESSAGE_FILE, SIZE_LABELS[i]);
    }
    m_SizeKey.Setup(m_Layout.FindTextBox("T_size_key"));
    m_SizeKey.SetSymbol(SYMBOL_KEY_R);
    ShowSize(*m_pSizeIndex);
    SetupWindow();
    SetupButtons();
    return oml::framework::RESULT_SUCCESS;
}

oml::framework::Result BsLeafSquare::Finalize()
{
    // (the game can end the window too)
    RestoreBackground();
    EndOnce();
    return oml::framework::RESULT_SUCCESS;
}

oml::framework::Result BsLeafSquare::Calc()
{
    switch (m_State) {
    case STATE_WAIT:
        if (IsScreenFree()) {
            ShowBackground();
            BeginPlace();
            m_IsPlaceOpen = true;
            m_State = STATE_IN;
        }
        break;
    case STATE_IN:
        if (MoveIn()) {
            m_Cursor.SetEnabled(true);
            m_State = STATE_MOVE;
        }
        break;
    case STATE_MOVE:
        UpdateMove();
        break;
    case STATE_MESSAGE:
        UpdateMessage();
        break;
    case STATE_OUT:
        if (MoveOut()) {
            m_State = STATE_END;
        }
        break;
    case STATE_END:
        StopSelf();
        return oml::framework::RESULT_SUCCESS;
    }
    if (m_IsPlaceOpen) {
        UpdatePlace();
    }
    if (m_State != STATE_WAIT && m_State != STATE_END && UpdatePictures()) {
        m_Layout.m_IsAnimationChanged = 1;
    }
    if (m_Layout.m_IsAnimationChanged) {
        m_Layout.Animate();
    }
    return oml::framework::RESULT_SUCCESS;
}

oml::framework::Result BsLeafSquare::Draw()
{
    if (m_State != STATE_WAIT && m_State != STATE_END) {
        ssys::ma::lyt::LayoutMgr::Get()->Register(&m_Layout, true);
    }
    return oml::framework::RESULT_SUCCESS;
}

void BsLeafSquare::SetupKey(LeafMenuLabel* key, const char* pane, Symbol symbol, const LeafMenuLabel& label, const char* labelPane)
{
    nw::lyt::TextBox* keyBox = m_Layout.FindTextBox(pane);
    nw::lyt::Pane* labelBox = m_Layout.FindPane(labelPane);
    key->Setup(keyBox);
    key->SetSymbol(symbol);
    // (their boxes are centered)
    const f32 keyWidth = key->GetWidth();
    const f32 labelWidth = label.GetWidth();
    const f32 left = -(keyWidth + KEY_GAP + labelWidth) / 2.0f;
    keyBox->SetTranslate(nn::math::VEC3(left + keyWidth / 2.0f, keyBox->m_Translate.y, 0.0f));
    labelBox->SetTranslate(nn::math::VEC3(left + keyWidth + KEY_GAP + labelWidth / 2.0f, labelBox->m_Translate.y, 0.0f));
}

void BsLeafSquare::SetupButtons()
{
    BeginButtons();
    PaneName hit, root, highlight;
    for (s32 i = 0; i < SIZE_NUM; i++) {
        hit.format("B_size_%02d", i);
        root.format("N_size_%02d", i);
        highlight.format("P_size_sel_%02d", i);
        m_pButtons[BUTTON_SIZE + i].Setup(&m_Layout, hit.getCString(), root.getCString(), highlight.getCString(), BUTTON_SIZE + i, 0,
                                          SE_SYS_DECIDE);
        // (so one can be pressed right after the other)
        m_pButtons[BUTTON_SIZE + i].SetImmediate(true);
    }
    m_pButtons[BUTTON_BACK].Setup(&m_Layout, "B_back", "N_back", "P_back_sel", BUTTON_BACK, BsMenuMgr::INPUT_B, SE_SYS_CANCEL);
    SetupWindowButtons();
    EndButtons();
    SetCursorKeys(false);
}

void BsLeafSquare::SetCursorKeys(bool isForButtons)
{
    m_Control.m_Flags2 = ButtonActionControl::ENABLE_TOUCH | ButtonActionControl::ENABLE_NODE_SHORTCUT |
                         (isForButtons ? ButtonActionControl::ENABLE_CURSOR_PERMANENT : 0);
    m_Control.SetFlags(ButtonActionControl::FLAG_100, isForButtons);
    if (!isForButtons) {
        m_Control.m_CursorInput = 0;
        BsMenuMgr::s_pInstance->m_HandMode = 0;
    }
}

void BsLeafSquare::EnableButtons()
{
    for (s32 i = 0; i < m_ButtonNum - LeafMenuDialog::BUTTON_NUM; i++) {
        if (m_pButtons[i].IsShown()) {
            m_pButtons[i].SetEnabled(true);
        }
    }
}

s32 BsLeafSquare::GetSize() const
{
    return SIZES[*m_pSizeIndex];
}

void BsLeafSquare::ShowSize(s32 index)
{
    *m_pSizeIndex = index;
    PaneName name;
    for (s32 i = 0; i < SIZE_NUM; i++) {
        name.format("P_size_on_%02d", i);
        SetVisible(name.getCString(), i == index);
    }
    m_Layout.m_IsAnimationChanged = 1;
}

void BsLeafSquare::UpdateMove()
{
    // the button that opens the menu closes everything
    if (!m_Control.IsSelectOkOngoing() && IsOpenTrig()) {
        SoundMgr::PlaySound(SE_SYS_CANCEL, 0.0f);
        Close(RESULT_CLOSE);
        return;
    }
    m_Control.Update();
    const s32 button = m_Cursor.TakePressed();
    if (button != LeafMenuCursor::BUTTON_NONE) {
        m_Layout.m_IsAnimationChanged = 1;
        if (button == BUTTON_BACK) {
            Close(RESULT_BACK);
        } else if (button < BUTTON_SIZE + SIZE_NUM) {
            ShowSize(button - BUTTON_SIZE);
        } else {
            Decide(button);
        }
        return;
    }
    if (m_Control.IsSelectOkOngoing()) {
        return;
    }
    if (BsMenuMgr::s_pInstance->IsPressed(BsMenuMgr::INPUT_R)) {
        SoundMgr::PlaySound(SE_SYS_DECIDE, 0.0f);
        ShowSize((*m_pSizeIndex + 1) % SIZE_NUM);
    }
    UpdateKeys();
    MoveSquare();
}

void BsLeafSquare::Hold(s32 button, u32 key)
{
    m_HeldButton = button;
    m_HeldKey = key;
}

void BsLeafSquare::MoveSquare()
{
    if (m_HeldButton != LeafMenuCursor::BUTTON_NONE && !Controller::IsHold(m_HeldKey)) {
        m_HeldButton = LeafMenuCursor::BUTTON_NONE;
    }
    const BsMenuMgr* mgr = BsMenuMgr::s_pInstance;
    s32 x = 0;
    s32 z = 0;
    if (mgr->IsTrigOrRepeat(BsMenuMgr::INPUT_DPAD_LEFT | BsMenuMgr::INPUT_CPAD_LEFT)) {
        x--;
    }
    if (mgr->IsTrigOrRepeat(BsMenuMgr::INPUT_DPAD_RIGHT | BsMenuMgr::INPUT_CPAD_RIGHT)) {
        x++;
    }
    if (mgr->IsTrigOrRepeat(BsMenuMgr::INPUT_DPAD_UP | BsMenuMgr::INPUT_CPAD_UP)) {
        z--;
    }
    if (mgr->IsTrigOrRepeat(BsMenuMgr::INPUT_DPAD_DOWN | BsMenuMgr::INPUT_CPAD_DOWN)) {
        z++;
    }
    if ((x == 0 && z == 0) || !MovePlace(x, z)) {
        return;
    }
    SoundMgr::PlaySound(SE_SYS_SCROLL_LIST_SELECTED, 0.0f);
    if (m_HeldButton != LeafMenuCursor::BUTTON_NONE) {
        Repeat(m_HeldButton);
    }
}

void BsLeafSquare::OpenDialog(const char* file, const Message& message, bool canUndo)
{
    m_HeldButton = LeafMenuCursor::BUTTON_NONE;
    m_Control.UnselectActive();
    SetCursorKeys(message.kind == Message::KIND_QUESTION);
    m_Dialog.Open(file, message, canUndo);
    m_State = STATE_MESSAGE;
}

void BsLeafSquare::UpdateMessage()
{
    if (!m_Dialog.Update()) {
        return;
    }
    m_Control.UnselectActive();
    const Message message = entry::Call(m_Dialog.TakeNext());
    if (!message.IsNone()) {
        OpenDialog(GetPlugin().messageFile, message, true);
        return;
    }
    SetCursorKeys(false);
    EnableButtons();
    m_Cursor.SetEnabled(true);
    m_State = STATE_MOVE;
}

void BsLeafSquare::EndOnce()
{
    if (m_IsPlaceOpen) {
        EndPlace();
        m_IsPlaceOpen = false;
    }
}

void BsLeafSquare::Close(Result result)
{
    m_Result = result;
    m_Cursor.SetEnabled(false);
    EndOnce();
    if (result == RESULT_CLOSE) {
        RestoreBackground();
    }
    m_State = STATE_OUT;
}
} // namespace menu
} // namespace leaf
