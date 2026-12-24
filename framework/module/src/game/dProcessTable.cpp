#include "game/dProcessTable.h"

#include "menu/dBsLeafMenuMgr.h"
#include "menu/dBsLeafMenu.h"
#include "sead/seadHeap.h"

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

struct ProcessTable
{
    ProcessInfo infos[PROC_LEAF_END];
    ProcessFactory factories[PROC_LEAF_END];
};
} // namespace

bool InstallProcessTable(sead::Heap* heap)
{
    ProcessTable* table = static_cast<ProcessTable*>(heap->tryAlloc(sizeof(ProcessTable), alignof(ProcessTable)));
    if (table == NULL) {
        return false;
    }
    std::memcpy(table->infos, ProcessManager::s_pInfos, PROC_LEAF_BEGIN * sizeof(ProcessInfo));
    std::memcpy(table->factories, ProcessManager::s_pFactories, PROC_LEAF_BEGIN * sizeof(ProcessFactory));
    for (s32 i = 0; i < CLASS_NUM; i++) {
        table->infos[s_Classes[i].info.index] = s_Classes[i].info;
        table->factories[s_Classes[i].info.index] = s_Classes[i].factory;
    }
    ProcessManager::SetTables(table->infos, table->factories, PROC_LEAF_END);
    return true;
}
} // namespace game
} // namespace leaf
