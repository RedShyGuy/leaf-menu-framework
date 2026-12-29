#include "menu/dBsLeafMenuMgr.h"

#include "Bs/dBsMenuMgr.h"
#include "demo/demo_Api.h"
#include "font/dMgr.h"
#include "game/dGameScreen.h"
#include "game/dMessageFile.h"
#include "game/dProcessTable.h"
#include "leaf/dPainter.h"
#include "leaf/dPlugin.h"
#include "menu/dBsLeafBuilder.h"
#include "menu/dBsLeafCatalog.h"
#include "menu/dBsLeafMenu.h"
#include "menu/dBsLeafPainter.h"
#include "menu/dBsLeafTitle.h"
#include "menu/dBsLeafUpdate.h"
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
#include "update/dUpdate.h"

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

bool BsLeafMenuMgr::CreateWindow(game::ProcName name)
{
    // (the heap of the menus, as BsMenuMgr::UpdateRequest)
    sead::ScopedCurrentHeapSetter setter(ssys::ma::lyt::GetAllocator()->m_pHeap);
    if (oml::framework::ProcessManager::Get()->CreateProcess(name, this, BsMenuMgr::MENU_NO_PROCESS, 0) ==
        NULL) {
        Diagnose(DIAGNOSE_MENU);
        return false;
    }
    return true;
}

void BsLeafMenuMgr::OpenWindow(game::ProcName name, State state)
{
    if (!m_IsStageEnded && CreateWindow(name)) {
        m_State = state;
    } else {
        ReturnToGame();
    }
}

void BsLeafMenuMgr::OpenKeyboard(const char* file, const Entry& entry)
{
    m_pTextEntry = &entry;
    if (keyboard::Open(file, entry)) {
        m_State = STATE_KEYBOARD;
    } else {
        OpenWindow(game::PROC_BS_LEAF_MENU, STATE_MENU);
    }
}

BsLeafMenuMgr::State BsLeafMenuMgr::GetNextState() const
{
    // (this may be another place, where building or painting does not work)
    if (m_pEntry != NULL && m_pEntry->kind == Entry::KIND_PAINTER && m_pEntry->painter->check().IsNone()) {
        return STATE_PAINTER;
    }
    if (m_pEntry == NULL || m_pEntry->kind != Entry::KIND_CATALOG) {
        return STATE_MENU;
    }
    return m_IsBuilding && m_pEntry->catalog->builder->check().IsNone() ? STATE_BUILDER : STATE_CATALOG;
}

void BsLeafMenuMgr::OpenMenu()
{
    m_IsStageEnded = false;
    BsLeafCatalog::SetPicking(false);
    BsLeafBuilder::SetReplacing(false);
    const State next = GetNextState();
    const game::ProcName name = next == STATE_BUILDER   ? game::PROC_BS_LEAF_BUILDER
                                : next == STATE_PAINTER ? game::PROC_BS_LEAF_PAINTER
                                : next == STATE_CATALOG ? game::PROC_BS_LEAF_CATALOG
                                                        : game::PROC_BS_LEAF_MENU;
    if (!game::IsStageEnding() && CreateWindow(name)) {
        game::HideGameScreen();
        m_State = next;
    } else {
        demo::EndPlayerThink();
        m_State = STATE_IDLE;
    }
}

void BsLeafMenuMgr::EndWindows()
{
    if (!m_IsStageEnded && m_Closing.gameMenu != Message::MENU_NONE &&
        BsMenuMgr::OpenMenuForResult(static_cast<BsMenuMgr::Menu>(m_Closing.gameMenu))) {
        m_State = STATE_GAME_MENU;
    } else {
        ReturnToGame();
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
    if (m_IsReady) {
        BsLeafTitle::Update();
        if (update::GetState() == update::STATE_FOUND && BsLeafTitle::IsShown() && BsLeafUpdate::s_pInstance == NULL &&
            !game::IsStageEnding() && !CreateWindow(game::PROC_BS_LEAF_UPDATE)) {
            update::Decline();
        }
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
    m_pEntry = BsLeafMenu::TakeNextEntry();
    m_Closing = BsLeafMenu::TakeClosing();
    if (m_pEntry == NULL || m_IsStageEnded) {
        EndWindows();
    } else if (m_pEntry->kind == Entry::KIND_CATALOG) {
        BsLeafCatalog::SetEntry(*m_pEntry);
        OpenWindow(game::PROC_BS_LEAF_CATALOG, STATE_CATALOG);
    } else if (m_pEntry->kind == Entry::KIND_PAINTER) {
        BsLeafPainter::SetEntry(*m_pEntry);
        OpenWindow(game::PROC_BS_LEAF_PAINTER, STATE_PAINTER);
    } else {
        OpenKeyboard(GetPlugin().messageFile, *m_pEntry);
    }
}

void BsLeafMenuMgr::UpdateCatalog()
{
    if (BsLeafCatalog::s_pInstance != NULL) {
        return;
    }
    m_Closing = BsLeafCatalog::TakeClosing();
    m_IsBuilding = BsLeafCatalog::IsPicking();
    if (BsLeafCatalog::GetResult() == BsLeafCatalog::RESULT_CLOSE || m_IsStageEnded) {
        EndWindows();
    } else if (BsLeafCatalog::GetResult() == BsLeafCatalog::RESULT_SEARCH) {
        OpenKeyboard(MESSAGE_FILE, BsLeafCatalog::GetSearchEntry());
    } else if (BsLeafCatalog::GetResult() == BsLeafCatalog::RESULT_BUILD) {
        BsLeafBuilder::SetEntry(*m_pEntry, BsLeafCatalog::GetSelectedItem());
        OpenWindow(game::PROC_BS_LEAF_BUILDER, STATE_BUILDER);
    } else if (BsLeafCatalog::IsPicking()) {
        // (nothing was picked: the last thing stays)
        OpenWindow(game::PROC_BS_LEAF_BUILDER, STATE_BUILDER);
    } else {
        OpenWindow(game::PROC_BS_LEAF_MENU, STATE_MENU);
    }
}

void BsLeafMenuMgr::UpdateBuilder()
{
    if (BsLeafBuilder::s_pInstance != NULL) {
        return;
    }
    if (BsLeafBuilder::GetResult() == BsLeafBuilder::RESULT_CLOSE || m_IsStageEnded) {
        m_IsBuilding = true;
        ReturnToGame();
        return;
    }
    const bool isPicking = BsLeafBuilder::GetResult() == BsLeafBuilder::RESULT_PICK;
    BsLeafCatalog::SetPicking(isPicking);
    if (!isPicking) {
        BsLeafBuilder::SetReplacing(false);
    }
    OpenWindow(game::PROC_BS_LEAF_CATALOG, STATE_CATALOG);
}

void BsLeafMenuMgr::UpdatePainter()
{
    if (BsLeafPainter::s_pInstance != NULL) {
        return;
    }
    if (BsLeafPainter::GetResult() == BsLeafPainter::RESULT_CLOSE || m_IsStageEnded) {
        ReturnToGame();
    } else {
        OpenWindow(game::PROC_BS_LEAF_MENU, STATE_MENU);
    }
}

void BsLeafMenuMgr::UpdateKeyboard()
{
    // (the map is still away)
    if (!keyboard::Update(*m_pTextEntry)) {
        return;
    }
    if (m_pEntry->kind == Entry::KIND_CATALOG) {
        OpenWindow(game::PROC_BS_LEAF_CATALOG, STATE_CATALOG);
    } else {
        OpenWindow(game::PROC_BS_LEAF_MENU, STATE_MENU);
    }
}

void BsLeafMenuMgr::UpdateGameMenu()
{
    // (with the place the game ends its menus itself)
    if (m_IsStageEnded || BsMenuMgr::IsIdle()) {
        ReturnToGame();
    }
}

void BsLeafMenuMgr::UpdateReturn()
{
    // the tabs end the order when they are back
    if (!demo::CheckOrder(demo::PLAYER_THINK, false)) {
        EndReturn();
        return;
    }
    if (--m_Timer == 0) {
        // (the tabs did not do it)
        demo::EndPlayerThink();
        EndReturn();
    }
}

void BsLeafMenuMgr::EndReturn()
{
    void (*function)() = m_Closing.function;
    m_Closing = NULL;
    m_State = STATE_IDLE;
    if (function != NULL && !m_IsStageEnded) {
        function();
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

oml::framework::Result BsLeafMenuMgr::Finalize()
{
    update::End();
    return oml::framework::RESULT_SUCCESS;
}

oml::framework::Result BsLeafMenuMgr::Calc()
{
    if (GetPlugin().onFrame != NULL) {
        GetPlugin().onFrame();
    }
    update::Update();
    entry::UpdateFolder(GetPlugin().root);
    entry::UpdateFolder(GetPlugin().protection);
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
    case STATE_CATALOG:
        UpdateCatalog();
        break;
    case STATE_BUILDER:
        UpdateBuilder();
        break;
    case STATE_PAINTER:
        UpdatePainter();
        break;
    case STATE_KEYBOARD:
        UpdateKeyboard();
        break;
    case STATE_GAME_MENU:
        UpdateGameMenu();
        break;
    case STATE_RETURN:
        UpdateReturn();
        break;
    }
    return oml::framework::RESULT_SUCCESS;
}
} // namespace menu
} // namespace leaf
