// The entry of the module. nn::ro calls OnLoad after the constructors of the global objects: the loader in code.bin
// (patch/src/dModuleLoader.cpp) runs at the end of SystemTask::enter, so the ProcessManager of the game and its tables
// are there.

#include "game/dProcessTable.h"
#include "game/dSelectButton.h"
#include "oml/framework/dProcessManager.h"

extern "C" void nnroOnLoad_()
{
    leaf::game::SeparateSelectButton();
    leaf::game::InstallProcessTable();
    oml::framework::ProcessManager::Get()->CreateProcess(leaf::game::PROC_BS_LEAF_MENU_MGR, 0, 0);
}

extern "C" void nnroOnExit_()
{
    // (the module stays loaded until the game ends)
}

extern "C" void nnroOnUnresolved_()
{
    // an import that is not linked was called: there are only imports from the static module, which always link
    __builtin_trap();
}
