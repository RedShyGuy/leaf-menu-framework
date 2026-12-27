#pragma once

#include "nn/Result.h"
#include "types.h"

namespace nn::os {
class Thread
{
public:
    // the argument of the function, which is copied onto the stack of the thread
    struct TypeInfo
    {
        size_t size;
        void (*copy)(const void* from, void* to);
        void (*destroy)(void* argument);
        void (*invoke)(void (*function)(uptr), const void* argument);
    };
    // the core of the application
    static const s32 CORE_DEFAULT = -2;

    Thread() = delete; // (the members have to be 0)
    // stackTop: its end; isAutoStack: the stack belongs to a stack manager
    nn::Result TryInitializeAndStartImpl(const TypeInfo& type, void (*function)(uptr), const void* argument, uptr stackTop,
                                         s32 priority, s32 core, bool isAutoStack);
    ~Thread(); // (it has to be over)

    bit32 m_Handle;
    bool m_IsFinalized;
    bool m_IsAutoStack;
};
} // namespace nn::os
