#pragma once

#include "types.h"
#include "Other/dController.h"

namespace leaf {
namespace menu {
// SELECT opens the menu and closes it from every page (game/dSelectButton.h). Not together with L: L, down and SELECT open
// the menu of Luma3DS.
inline bool IsOpenTrig()
{
    return Controller::IsTrig(Controller::SELECT) && !Controller::IsHold(Controller::L);
}
} // namespace menu
} // namespace leaf
