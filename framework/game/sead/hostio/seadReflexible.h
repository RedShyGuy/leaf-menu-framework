#pragma once

#include "types.h"
#include "sead/hostio/seadNodeEventListener.h"

namespace sead::hostio {
class Reflexible : public ::sead::hostio::NodeEventListener
{
public:
    Reflexible() {}
};
} // namespace sead::hostio
