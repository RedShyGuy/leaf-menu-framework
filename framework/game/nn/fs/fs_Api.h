#pragma once

#include "types.h"
#include "nn/Result.h"

namespace nn::fs {
nn::Result Unmount(const char* path);
nn::Result MountSdmc(const char* name);
} // namespace nn::fs
