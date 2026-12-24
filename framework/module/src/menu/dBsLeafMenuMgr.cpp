#include "menu/dBsLeafMenuMgr.h"

#include "Bs/dBsMenuMgr.h"
#include "demo/demo_Api.h"
#include "font/dMgr.h"
#include "game/dGameScreen.h"
#include "game/dMessageFile.h"
#include "game/dProcessTable.h"
#include "leaf/dPlugin.h"
#include "menu/dBsLeafMenu.h"
#include "menu/dLeafMenuEntry.h"
#include "menu/dLeafMenuInput.h"
#include "menu/dLeafMenuKeyboard.h"
#include "menu/dLeafMenuLabel.h"
#include "oml/framework/dProcessManager.h"
#include "script/dUiMgr.h"
#include "sead/seadHeapMgr.h"
#include "settings/dSettings.h"
#include "ssys/ma/dAllocator.h"
#include "ssys/ma/lyt/lyt_Api.h"

namespace leaf {
namespace menu {
namespace {
// an order that can start does so in the next frames
const u8 ORDER_FRAMES = 10;
// the map and the tabs need less than a second to come back
const u8 RETURN_FRAMES = 90;
} // namespace

bool BsLeafMenuMgr::Prepare(DiagnoseStep* step)
{
    const font::Mgr* fonts = font::Mgr::s_pInstance;
    if (fonts == NULL || fonts->GetFont(font::GARDEN_MSG_16) == NULL || fonts->GetFont(font::GARDEN_RUBY) == NULL) {
        *step = DIAGNOSE_FONTS;
        return false;
    }
    if (script::UiMgr::s_pInstance == NULL) {
        *step = DIAGNOSE_UI_MGR;
        return false;
    }
    *step = DIAGNOSE_MESSAGE;
    sead::Heap* heap = sead::HeapMgr::s_pInstance->getCurrentHeap();
    return game::AddMessageFile(MESSAGE_FILE, heap) && game::AddMessageFile(GetPlugin().messageFile, heap);
}

void BsLeafMenuMgr::RequestMenu()
{
    // (only where the player may open a menu of the game: not in dialogues, demos or on the title screen)
    if (game::IsStageEnding() || !BsMenuMgr::IsIdle() || !BsMenuMgr::CanOpenMenuThink()) {
        return;
    }
    if (demo::MakeOrderPlayerThink(BsMenuMgr::MENU_NO_PROCESS)) {
        m_Timer = ORDER_FRAMES;
        m_State = STATE_ORDER;
    }
}

bool BsLeafMenuMgr::CreateMenu()
{
    // (the heap of the menus, as BsMenuMgr::UpdateRequest)
    sead::ScopedCurrentHeapSetter setter(ssys::ma::lyt::GetAllocator()->m_pHeap);
    if (oml::framework::ProcessManager::Get()->CreateProcess(game::PROC_BS_LEAF_MENU, this,
                                                             BsMenuMgr::MENU_NO_PROCESS, 0) == NULL) {
        Diagnose(DIAGNOSE_MENU);
        return false;
    }
    m_State = STATE_MENU;
    return true;
}

void BsLeafMenuMgr::OpenMenu()
{
    m_IsStageEnded = false;
    if (!game::IsStageEnding() && CreateMenu()) {
        game::HideGameScreen();
    } else {
        demo::EndPlayerThink();
        m_State = STATE_IDLE;
    }
}

void BsLeafMenuMgr::ReturnToGame()
{
    if (!m_IsStageEnded) {
        game::ShowGameScreen();
        if (!game::HasTabs()) {
            demo::EndPlayerThink();
        }
    }
    // (else the order goes with the place)
    m_Timer = RETURN_FRAMES;
    m_State = STATE_RETURN;
}

void BsLeafMenuMgr::UpdateIdle()
{
    DiagnoseStep missing = DIAGNOSE_MESSAGE;
    if (!m_IsReady) {
        m_IsReady = Prepare(&missing);
    }
    if (!IsOpenTrig()) {
        return;
    }
    if (!m_IsReady) {
        Diagnose(missing);
        return;
    }
    RequestMenu();
}

void BsLeafMenuMgr::UpdateMenu()
{
    if (BsLeafMenu::s_pInstance != NULL) {
        return;
    }
    m_pTextEntry = BsLeafMenu::TakeTextEntry();
    if (m_pTextEntry == NULL || m_IsStageEnded) {
        ReturnToGame();
    } else if (keyboard::Open(*m_pTextEntry)) {
        m_State = STATE_KEYBOARD;
    } else if (!CreateMenu()) {
        ReturnToGame();
    }
}

void BsLeafMenuMgr::UpdateKeyboard()
{
    // (the map is still away)
    if (keyboard::Update(*m_pTextEntry) && (m_IsStageEnded || !CreateMenu())) {
        ReturnToGame();
    }
}

void BsLeafMenuMgr::UpdateReturn()
{
    // the tabs end the order when they are back
    if (!demo::CheckOrder(demo::PLAYER_THINK, false)) {
        m_State = STATE_IDLE;
        return;
    }
    if (--m_Timer == 0) {
        // (the tabs did not do it)
        demo::EndPlayerThink();
        m_State = STATE_IDLE;
    }
}

oml::framework::Result BsLeafMenuMgr::Initialize()
{
    settings::Load();
    if (GetPlugin().onStart != NULL) {
        GetPlugin().onStart();
    }
    return oml::framework::RESULT_SUCCESS;
}

oml::framework::Result BsLeafMenuMgr::Calc()
{
    if (GetPlugin().onFrame != NULL) {
        GetPlugin().onFrame();
    }
    entry::UpdateFolder(GetPlugin().root);
    // (kept: the next place may be there before the end of the menu is seen)
    m_IsStageEnded = m_IsStageEnded || game::IsStageEnding();
    switch (m_State) {
    case STATE_IDLE:
        UpdateIdle();
        break;
    case STATE_ORDER:
        if (demo::CheckOrder(demo::PLAYER_THINK, true)) {
            OpenMenu();
        } else if (--m_Timer == 0) {
            m_State = STATE_IDLE;
        }
        break;
    case STATE_MENU:
        UpdateMenu();
        break;
    case STATE_KEYBOARD:
        UpdateKeyboard();
        break;
    case STATE_RETURN:
        UpdateReturn();
        break;
    }
    return oml::framework::RESULT_SUCCESS;
}
} // namespace menu
} // namespace leaf
