#pragma once

#include "types.h"
#include "sead/seadHandleBase.h"

namespace sead {
// The handle of an opened file (closed by the destructor). The functions and.
class FileHandle : public ::sead::HandleBase
{
public:
    FileHandle() : HandleBase(), mDivSize(0) {}
    virtual ~FileHandle();

    // the size of the pieces in which the file is read (0: at once)
    u32 mDivSize; // 0x2C
};
ASSERT_SIZE(FileHandle, 0x30);
} // namespace sead
