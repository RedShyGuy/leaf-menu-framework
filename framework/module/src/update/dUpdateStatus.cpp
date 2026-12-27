#include "update/dUpdateStatus.h"

#include "leaf/dUpdate.h"
#include "settings/dSettings.h"

namespace leaf {
namespace update {
Status g_Status;

State GetState()
{
    return g_Status.state;
}

const char* GetVersion()
{
    return g_Status.version;
}

s32 GetPercent()
{
    // (in KB: the product has to fit into 32 bits)
    const s32 total = g_Status.totalSize / 1024;
    const s32 loaded = g_Status.loadedSize / 1024;
    return total <= 0 ? 0 : loaded >= total ? 100 : loaded * 100 / total;
}

void Accept()
{
    g_Status.isAccepted = true;
}

void Decline()
{
    g_Status.state = STATE_OVER;
}

void Cancel()
{
    g_Status.isCancelled = true;
}

void End()
{
    if (g_Status.end != NULL) {
        g_Status.end();
    }
}
} // namespace update

s32 IsUpdateSearched()
{
    return settings::g_MenuSettings.isUpdateIgnored == 0;
}

void SetUpdateSearched(s32 value)
{
    settings::g_MenuSettings.isUpdateIgnored = value == 0;
}
} // namespace leaf
