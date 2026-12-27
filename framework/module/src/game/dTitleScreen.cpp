#include "game/dTitleScreen.h"

#include "applet/dState.h"
#include "game/dProcessTable.h"
#include "oml/framework/dProcessManager.h"

namespace leaf {
namespace game {
namespace {
typedef oml::framework::Process Process;

// what lies before the functions of a virtual table, and the place of Process::CanCalc in it (oml/framework/dProcess.h)
const u32 TABLE_HEAD = 2;
const u32 CAN_CALC = TABLE_HEAD + 8;
const u32 TABLE_SIZE = TABLE_HEAD + 32; // (BsTitle has 22 functions)

// The virtual table of the title screen with another CanCalc. Its class lies in a module of the game (ModuleVillage.cro), so
// its members are not known for every version; this way nothing of them is needed.
uptr s_Table[TABLE_SIZE];
const uptr* s_pOriginalTable = NULL;
Process* s_pPaused = NULL;

bool CannotCalc(const Process*)
{
    return false;
}

Process* FindTitle()
{
    return oml::framework::ProcessManager::Get()->FindProcess(PROC_BS_TITLE, NULL);
}

const uptr*& GetTable(Process* process)
{
    return *reinterpret_cast<const uptr**>(process);
}
} // namespace

bool IsTitleScreen()
{
    return FindTitle() != NULL;
}

void PauseTitleScreen(bool isPaused)
{
    Process* title = FindTitle();
    if (isPaused && title != NULL && s_pPaused == NULL) {
        s_pOriginalTable = GetTable(title);
        std::memcpy(s_Table, s_pOriginalTable - TABLE_HEAD, sizeof(s_Table));
        s_Table[CAN_CALC] = reinterpret_cast<uptr>(CannotCalc);
        GetTable(title) = s_Table + TABLE_HEAD;
        s_pPaused = title;
    } else if (!isPaused && s_pPaused != NULL) {
        // (it is gone when something else has ended the place)
        if (title == s_pPaused && GetTable(title) == s_Table + TABLE_HEAD) {
            GetTable(title) = s_pOriginalTable;
        }
        s_pPaused = NULL;
    }
}

void RestartGame()
{
    applet::g_State.isRestartRequested = 1;
}
} // namespace game
} // namespace leaf
