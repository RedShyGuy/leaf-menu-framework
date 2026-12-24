#pragma once

#include "types.h"

namespace ssys::ma {
class Allocator;
} // namespace ssys::ma

namespace ssys::ma::lyt {
Allocator* GetAllocator();
Allocator* GetDeviceAllocator();
} // namespace ssys::ma::lyt
