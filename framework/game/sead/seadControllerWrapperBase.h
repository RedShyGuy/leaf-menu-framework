#pragma once

#include "types.h"
#include "sead/RuntimeTypeInfo/seadDerive.h"
#include "sead/seadControllerBase.h"
#include "sead/seadIDisposer.h"

namespace sead {
class Controller;
} // namespace sead

namespace sead::RuntimeTypeInfo {
class Interface;
} // namespace sead::RuntimeTypeInfo

namespace sead {
// A controller that follows another one
class ControllerWrapperBase : public ::sead::ControllerBase, public ::sead::IDisposer
{
public:
    ControllerWrapperBase();
    // whether the class is the one of typeInfo or derives from it
    virtual bool isKindOf(const RuntimeTypeInfo::Interface* typeInfo) const
    {
        if (typeInfo == getTypeInfoStatic()) {
            return true;
        }
        return ControllerBase::isKindOf(typeInfo);
    }
    virtual const RuntimeTypeInfo::Interface* getTypeInfo() const
    {
        return getTypeInfoStatic();
    }
    // the type information of the class
    static const RuntimeTypeInfo::Interface* getTypeInfoStatic()
    {
        static const RuntimeTypeInfo::Derive<ControllerBase> s_TypeInfo;
        return &s_TypeInfo;
    }
    virtual ~ControllerWrapperBase();
    // the state from the controller
    virtual void calc(u32 prevHold, bool prevPointerOn) = 0; // slot 0x10
    // (the original falls into setIdleBase_ with a nop)
    virtual void setIdle_();
    virtual bool isIdle_();

    Controller* mController; // 0x144
    bool mIsEnable;          // 0x148
    alignas(4) u8 mNode[0x8];          // 0x14C, in Controller::mWrappers, ListNode
    u8 field_0x154[0x20];    // 0x154 (not set by the constructors)
};
ASSERT_SIZE(ControllerWrapperBase, 0x174);
} // namespace sead
