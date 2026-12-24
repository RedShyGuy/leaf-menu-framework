#pragma once

#include "types.h"
#include "Other/dBase.h"
#include "oml/framework/dProcess.h"
#include "state/dMode.h"

// The map of the menu (BsMenuMgr creates it): by the stage it creates the map process of the town (BsMenuMapVillage)
// or one of the maps in the CRO modules (tour, island, the train ride at the start, Main Street, the Happy Home
// Showcase) and passes the calls of the menu on to it.
class BsMenuMap : public ::Base, public ::state::Mode<BsMenuMap>
{
public:
    // m_Mode: the map process that was created
    enum MapKind
    {
        MODE_VILLAGE = 0,          // BsMenuMapVillage (the town, the Town Hall, the amiibo camera)
        MODE_ISLAND = 1,           // BsMenuMapIsland (stage::KIND_TOUR)
        MODE_SELECT = 2,           // BsMenuMapSelect (the train ride at the start of the game)
        MODE_LOBBY = 3,            // BsMenuMapLobby (stage::KIND_ISLAND)
        MODE_MODEL_HOME = 4,       // BsMenuMapModelHome (stage::KIND_EXHIBITION)
        MODE_SHOPPING_STREET = 5,  // BsMenuMapShoppingStreet (stage::KIND_DOWNTOWN)
        MODE_NUM = 6,
    };

    BsMenuMap()
        : m_Unknown0x38(0), m_Unknown0x39(1), m_IsSelectPending(false), m_PendingIsDecided(0), m_Mode(MODE_VILLAGE),
          m_PendingGroup(0)
    {
        m_Unknown0x3A[0] = 0;
        m_Unknown0x3A[1] = 0;
        m_Unknown0x3A[2] = 0;
        m_Unknown0x3A[3] = 0;
        s_pInstance = this;
    }
    ~BsMenuMap();
    oml::framework::Result Initialize();
    oml::framework::Result Finalize();
    oml::framework::Result Calc();
    oml::framework::Result Draw();

    // the map process has finished its Initialize (set by the map processes)
    static u8 s_IsLoaded;
    static BsMenuMap* s_pInstance;

    u8 m_Unknown0x38;       // 0x38
    u8 m_Unknown0x39;       // 0x39 (1 after the constructor)
    u8 m_Unknown0x3A[4];    // 0x3A
    bool m_IsSelectPending; // 0x3E SelectByCursor waits for the map
    s8 m_PendingIsDecided;  // 0x3F
    u8 m_Mode;              // 0x40 MapKind (read by BsMenuMapBase::Load)
    s32 m_PendingGroup;     // 0x44
};
ASSERT_SIZE(BsMenuMap, 0x48);
