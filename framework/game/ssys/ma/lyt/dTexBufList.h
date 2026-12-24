#pragma once

#include "types.h"
#include "ssys/st/dList.h"

namespace ssys::ma::lyt {
// the VRAM images of an ArcResourceAccessorVRAM.
class TexBufList : public ::ssys::st::List
{
public:
    TexBufList() {} // (inline)
    virtual ~TexBufList();
};
ASSERT_SIZE(TexBufList, 0xC);
} // namespace ssys::ma::lyt
