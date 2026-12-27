#include "game/dLanguage.h"

#include "Other/dRegion.h"
#include "script/dTalkSystem.h"

namespace leaf {
namespace game {
namespace {
const u32 REGION_NUM = 10;
} // namespace

s32 GetLanguage()
{
    const u32 region = GetRegion();
    return region < REGION_NUM ? script::TalkFile::s_RegionLanguages[region] : 0;
}
} // namespace game
} // namespace leaf
