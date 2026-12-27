#pragma once

#include "types.h"

namespace net {
// The connection to the access point (nn::ac). It counts who needs it, so the game can use it at the same time.
class AcConnection
{
public:
    AcConnection() = delete; // (only what is used is here)
    // blocks until it is there; false: there is none (errorCode: that of the game, 022-....)
    static bool Connect(u32* errorCode);
    static void Disconnect();

    static AcConnection* s_pInstance;
};
} // namespace net
