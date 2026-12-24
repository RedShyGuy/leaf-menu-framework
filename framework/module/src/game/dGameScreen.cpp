#include "game/dGameScreen.h"

#include "Bs/dBsMenuMap.h"
#include "Bs/dBsMenuMgr.h"
#include "Bs/dBsMenuTab.h"

namespace leaf {
namespace game {
namespace {
// BsMenuMgr::s_Unknown950D25 (the map) and BsMenuMgr::s_RoomMgrState (the room)
const u8 SCREEN_CLOSE = 0;
const u8 SCREEN_OPEN = 1;
} // namespace

void HideGameScreen()
{
    const BsMenuMgr* mgr = BsMenuMgr::s_pInstance;
    if (mgr->m_pBsMenuMap != NULL) {
        BsMenuMgr::s_Unknown950D25 = SCREEN_CLOSE;
    } else {
        BsMenuTab::s_Flags = (BsMenuTab::s_Flags & ~BsMenuTab::FLAG_MAP_2) | BsMenuTab::FLAG_MAP_4;
    }
    if (mgr->m_pRoomMgr != NULL) {
        BsMenuMgr::s_RoomMgrState = SCREEN_CLOSE;
    }
    BsMenuMgr::s_Unknown950D24 = BsMenuTab::REQUEST_TAB_OUT;
}

bool IsStageEnding()
{
    return BsMenuMgr::s_pInstance == NULL || BsMenuMgr::s_pInstance->m_IsLocked;
}

bool HasTabs()
{
    return BsMenuMgr::s_pInstance->m_pBsMenuTab != NULL;
}

bool IsGameScreenHidden()
{
    return (BsMenuTab::s_Flags & BsMenuTab::FLAG_MAP_4) != 0;
}

void ShowGameScreen()
{
    BsMenuMgr::s_Unknown950D25 = SCREEN_OPEN;
    BsMenuMgr::s_RoomMgrState = SCREEN_OPEN;
    if (BsMenuMgr::s_pInstance->m_pBsMenuMap != NULL && BsMenuMap::s_IsLoaded != 0) {
        BsMenuMgr::s_Unknown950D24 = BsMenuTab::REQUEST_TAB_IN;
    } else {
        BsMenuMgr::s_Unknown950D24 = BsMenuTab::REQUEST_MAP_SYNC;
    }
}
} // namespace game
} // namespace leaf
