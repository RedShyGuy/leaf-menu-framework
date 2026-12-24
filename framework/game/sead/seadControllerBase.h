#pragma once

#include "types.h"
#include "sead/RuntimeTypeInfo/seadRoot.h"

namespace sead::RuntimeTypeInfo {
class Interface;
} // namespace sead::RuntimeTypeInfo

namespace sead {
// The state of a controller: the pad bits (hold/trigger/release/repeat), two sticks, two analog triggers and a
// pointer.
class ControllerBase
{
public:
    ControllerBase(s32 padBitMax, s32 leftStickCrossStartBit, s32 rightStickCrossStartBit, s32 touchKeyBit);
    // whether the class is the one of typeInfo or derives from it
    virtual bool isKindOf(const RuntimeTypeInfo::Interface* typeInfo) const
    {
        return typeInfo == getTypeInfoStatic();
    }
    virtual const RuntimeTypeInfo::Interface* getTypeInfo() const
    {
        return getTypeInfoStatic();
    }
    // the type information of the class
    static const RuntimeTypeInfo::Interface* getTypeInfoStatic()
    {
        static const RuntimeTypeInfo::Root s_TypeInfo;
        return &s_TypeInfo;
    }

    u32 mPadTrig;                     // 0x004
    u32 mPadRelease;                  // 0x008
    u32 mPadRepeat;                   // 0x00C
    u32 mPointerFlag;                 // 0x010
    alignas(4) u8 mPointerS32[0x8];         // 0x014, Vector2<s32>
    alignas(4) u8 mPointerBound[0x10];     // 0x01C, the area of the pointer (none while min > max), BoundBox2<f32>
    u32 mPadHoldCounts[32];           // 0x02C, frames each bit is held
    u8 mPadRepeatDelays[32];          // 0x0AC
    u8 mPadRepeatPulses[32];          // 0x0CC
    f32 mLeftStickHoldThreshold;      // 0x0EC
    f32 mRightStickHoldThreshold;     // 0x0F0
    f32 mLeftStickReleaseThreshold;   // 0x0F4
    f32 mRightStickReleaseThreshold;  // 0x0F8
    s32 mPadBitMax;                   // 0x0FC, at most 32
    s32 mLeftStickCrossStartBit;      // 0x100, -1: no bits
    s32 mRightStickCrossStartBit;     // 0x104
    s32 mTouchKeyBit;                 // 0x108, the pad bit of the touch (-1: none)
    s32 mIdleFrame;                   // 0x10C
    u32 mPadHold;                     // 0x110
    alignas(4) u8 mPointer[0x8];            // 0x114, Vector2<f32>
    alignas(4) u8 mLeftStick[0x8];          // 0x11C, Vector2<f32>
    alignas(4) u8 mRightStick[0x8];         // 0x124, Vector2<f32>
    f32 mLeftAnalogTrigger;           // 0x12C
    f32 mRightAnalogTrigger;          // 0x130
};
ASSERT_SIZE(ControllerBase, 0x134);
} // namespace sead
