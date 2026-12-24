#pragma once

#include "types.h"

namespace sead::hostio {
class LifeCheckable
{
public:
    LifeCheckable() {}
    // the one slot of the vtables of all host I/O nodes (65 classes: the HioNodes of the game, the sead managers, the
    // sound subsets, ptcl); every one of them points to this copy, which returns 1.
    virtual bool vf_0x00() { return true; }
};
} // namespace sead::hostio
