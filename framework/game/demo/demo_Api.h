#pragma once

#include "types.h"

namespace demo {
enum OrderID
{
    ORDER_0 = 0,
    INTERACT = 1,
    DEFAULT_TALK = 2,
    ORDER_3 = 3,
    WARP = 4,
    ORDER_5 = 5,
    CREDITS = 6,
    PLAYER_THINK = 7,
    ISLAND_FORCE_LEAVE_THINK = 8,
    ORDER_9 = 9,
    SAVE = 10,
    ORDER_11 = 11,
    NETGAME_LOCK = 12,
    ORDER_13 = 13,
    REVOKED_PLAYER_CONTROL = 14, // CheckOrder: any order; a free order has this id
    ORDER_15 = 15,
    ORDER_ID_NUM = 14,
};

// the current order is of the kind (REVOKED_PLAYER_CONTROL: any); checkState: only while it runs and its result is not 2
bool CheckOrder(OrderID id, bool checkState = false);
bool MakeOrderPlayerThink(u8 param);
bool EndPlayerThink();
} // namespace demo
