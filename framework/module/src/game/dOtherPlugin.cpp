#include "game/dOtherPlugin.h"

#include "nn/svc/svc_Api.h"

namespace leaf {
namespace game {
namespace {
// where Luma3DS puts a plugin: its header, then its code
const uptr PLUGIN_ADDRESS = 0x07000000;
const u32 PLUGIN_MAGIC = 0x24584733; // "3GX$"
const u32 PERMISSION_READ = 1;
} // namespace

bool IsPluginLoaded()
{
    nn::svc::MemoryInfo info;
    nn::svc::PageInfo page;
    if (nn::svc::QueryMemory(&info, &page, PLUGIN_ADDRESS).IsFailure() || info.state == 0 ||
        (info.permission & PERMISSION_READ) == 0) {
        return false;
    }
    return *reinterpret_cast<const u32*>(PLUGIN_ADDRESS) == PLUGIN_MAGIC;
}
} // namespace game
} // namespace leaf
