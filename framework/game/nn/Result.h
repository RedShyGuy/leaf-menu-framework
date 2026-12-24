#pragma once

// nn::Result - the 32 bit result code returned by system calls and IPC commands.

#include "types.h"

namespace nn {
class Result
{
public:
    Result() : mValue(0) {}
    Result(bit32 value) : mValue(value) {}

    bool IsFailure() const { return (mValue & FAILURE_BIT) != 0; }
    bool IsSuccess() const { return !IsFailure(); }

private:
    static const bit32 FAILURE_BIT = 0x80000000;  // the sign bit of the level

    bit32 mValue;
};
} // namespace nn
