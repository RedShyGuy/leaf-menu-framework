#pragma once

#include "types.h"
#include "oml/framework/dProcess.h"

class Base : public ::oml::framework::Process
{
public:
    Base() {}
    virtual ~Base() {}
    virtual bool CanInitialize() const;
    virtual void HandleInitializationResult(oml::framework::Result result);
    virtual bool CanFinalize() const;
    virtual void HandleFinalizationResult(oml::framework::Result result);
    virtual bool CanCalc() const;
    virtual void HandleCalcResult(oml::framework::Result result);
    virtual bool CanDraw() const;
    virtual u32 GetTypeMask();
};
ASSERT_SIZE(Base, 0x14);
