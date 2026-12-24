#pragma once

#include "types.h"
#include "sead/hostio/seadPropertyEventListener.h"

namespace sead::hostio {
class NodeEventListener : public ::sead::hostio::PropertyEventListener
{
public:
    NodeEventListener() {}
};
} // namespace sead::hostio
