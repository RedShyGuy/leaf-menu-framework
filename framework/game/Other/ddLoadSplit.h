#pragma once

#include "types.h"
#include "ssys/ma/dLoadSplit.h"

// a LoadSplit of the game (an implicit constructor: value-initialized members are cleared first)
class dLoadSplit : public ::ssys::ma::LoadSplit
{
public:
    // (implicit) dLoadSplit();
    virtual ~dLoadSplit() {}
};
