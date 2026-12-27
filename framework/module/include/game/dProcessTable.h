#pragma once

#include "types.h"
#include "oml/framework/dProcessManager.h"

namespace sead {
class Heap;
} // namespace sead

namespace leaf {
namespace game {
// a class of the game
const oml::framework::ProcessIndex PROC_BS_TITLE = 530;

// the process classes of the module: their indices follow those of the game
enum ProcName
{
    PROC_LEAF_BEGIN = 0x29D, // PROC_NAME_COUNT of the game (Other/dProcMgr.h)
    PROC_BS_LEAF_MENU_MGR = PROC_LEAF_BEGIN,
    PROC_BS_LEAF_MENU,
    PROC_BS_LEAF_CATALOG,
    PROC_BS_LEAF_BUILDER,
    PROC_BS_LEAF_PAINTER,
    PROC_BS_LEAF_TITLE,
    PROC_BS_LEAF_UPDATE,
    PROC_LEAF_END,
};

// Replaces the process tables of the game with copies that also have the process classes of the module, so
// ProcessManager::CreateProcess makes them like any other process. The copies stay in heap until the game ends: they are too
// large for the memory of the module. False when there is no room.
bool InstallProcessTable(sead::Heap* heap);
} // namespace game
} // namespace leaf
