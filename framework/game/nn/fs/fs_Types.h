#pragma once

// Types of nn::fs that the IPC layer and the archives pass around.

#include "types.h"

namespace nn::fs {
// how a file is opened
const u32 OPEN_MODE_READ = 1 << 0;
const u32 OPEN_MODE_WRITE = 1 << 1;
const u32 OPEN_MODE_CREATE = 1 << 2;

// lower the alignment with GCC
typedef s64 s64_align4 __attribute__((aligned(4)));
} // namespace nn::fs
