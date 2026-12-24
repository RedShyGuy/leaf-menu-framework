#pragma once

#include "types.h"
#include "sead/RuntimeTypeInfo/seadDerive.h"
#include "sead/seadControllerWrapperBase.h"

namespace sead::RuntimeTypeInfo {
class Interface;
} // namespace sead::RuntimeTypeInfo

namespace sead {
// A controller with the pad bits of another one in another order.
class ControllerWrapper : public ::sead::ControllerWrapperBase
{
public:
    ControllerWrapper();
    // whether the class is the one of typeInfo or derives from it
    virtual bool isKindOf(const RuntimeTypeInfo::Interface* typeInfo) const
    {
        if (typeInfo == getTypeInfoStatic()) {
            return true;
        }
        return ControllerWrapperBase::isKindOf(typeInfo);
    }
    virtual const RuntimeTypeInfo::Interface* getTypeInfo() const
    {
        return getTypeInfoStatic();
    }
    // the type information of the class
    static const RuntimeTypeInfo::Interface* getTypeInfoStatic()
    {
        static const RuntimeTypeInfo::Derive<ControllerWrapperBase> s_TypeInfo;
        return &s_TypeInfo;
    }
    // (the original falls into the destructor of ControllerWrapperBase with a nop)
    virtual ~ControllerWrapper() {}
    virtual void calc(u32 prevHold, bool prevPointerOn);

    u8 mPadConfig[28]; // 0x174, the bit of the controller of each pad bit
};
ASSERT_SIZE(ControllerWrapper, 0x190);
} // namespace sead
