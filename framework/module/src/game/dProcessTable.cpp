#include "game/dProcessTable.h"

#include "menu/dBsLeafMenuMgr.h"
#include "menu/dBsLeafMenu.h"

namespace leaf {
namespace game {
namespace {
typedef oml::framework::Process Process;
typedef oml::framework::ProcessFactory ProcessFactory;
typedef oml::framework::ProcessInfo ProcessInfo;
typedef oml::framework::ProcessManager ProcessManager;

struct ProcessClass
{
    ProcessInfo info;
    ProcessFactory factory;
};

// (the priorities are behind those of the game: the menus calculate and draw last)
const ProcessClass s_Classes[] = {
    {{PROC_BS_LEAF_MENU_MGR, "BsLeafMenuMgr", 0x1000, 0x1000},
     {&Process::Create<menu::BsLeafMenuMgr>, &Process::Destroy}},
    {{PROC_BS_LEAF_MENU, "BsLeafMenu", 0x1001, 0x1001},
     {&Process::Create<menu::BsLeafMenu>, &Process::Destroy}},
};
const s32 CLASS_NUM = sizeof(s_Classes) / sizeof(s_Classes[0]);
static_assert(CLASS_NUM == PROC_LEAF_END - PROC_LEAF_BEGIN, "a process class without a table entry");

ProcessInfo s_Infos[PROC_LEAF_END];
ProcessFactory s_Factories[PROC_LEAF_END];
} // namespace

void InstallProcessTable()
{
    std::memcpy(s_Infos, ProcessManager::s_pInfos, PROC_LEAF_BEGIN * sizeof(ProcessInfo));
    std::memcpy(s_Factories, ProcessManager::s_pFactories, PROC_LEAF_BEGIN * sizeof(ProcessFactory));
    for (s32 i = 0; i < CLASS_NUM; i++) {
        s_Infos[s_Classes[i].info.index] = s_Classes[i].info;
        s_Factories[s_Classes[i].info.index] = s_Classes[i].factory;
    }
    ProcessManager::SetTables(s_Infos, s_Factories, PROC_LEAF_END);
}
} // namespace game
} // namespace leaf
