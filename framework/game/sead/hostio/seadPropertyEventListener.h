#pragma once

#include "types.h"
#include "sead/hostio/seadLifeCheckable.h"

namespace sead::hostio {
class PropertyEventListener : public ::sead::hostio::LifeCheckable
{
public:
    PropertyEventListener() {}
};
} // namespace sead::hostio
