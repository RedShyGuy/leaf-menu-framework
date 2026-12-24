#pragma once

#include "types.h"
#include "oml/framework/dProcessManager.h"

namespace leaf {
namespace game {
// the process classes of the module: their indices follow those of the game
enum ProcName
{
    PROC_LEAF_BEGIN = 0x29D, // PROC_NAME_COUNT of the game (Other/dProcMgr.h)
    PROC_BS_LEAF_MENU_MGR = PROC_LEAF_BEGIN,
    PROC_BS_LEAF_MENU,
    PROC_LEAF_END,
};

// Replaces the process tables of the game with copies that also have the process classes of the module, so
// ProcessManager::CreateProcess makes them like any other process.
void InstallProcessTable();
} // namespace game
} // namespace leaf
