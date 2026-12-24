#pragma once

#include "types.h"

namespace nn::os {
class MemoryBlockBase;
} // namespace nn::os

namespace nn::os::detail {
// gives block a range of the normal memory (size: whole pages); returns its address, 0 when there is no room
uptr AllocateFromMemoryBlockSpace(MemoryBlockBase* block, size_t size);
} // namespace nn::os::detail
