#pragma once

#include "types.h"
#include "update/dUpdate.h"

namespace leaf {
namespace update {
// What the thread of the updater and the game tell each other.
struct Status
{
    volatile State state;
    void (*end)(); // (of the thread; NULL: there was none)
    volatile bool isCancelled;
    volatile bool isAccepted;
    volatile u32 loadedSize;
    volatile u32 totalSize;
    char version[VERSION_SIZE]; // (from STATE_FOUND on)
};
extern Status g_Status;
} // namespace update
} // namespace leaf
