#pragma once

#include "types.h"
#include "nw/lyt/lyt_ArcResourceAccessor.h"
#include "nw/lyt/lyt_Types.h"
#include "ssys/ma/lyt/dTexBufList.h"

namespace ssys::ma::lyt {
// an archive accessor that copies the texture images (BCLIM) to VRAM, or uses them in place in device memory.
class ArcResourceAccessorVRAM : public ::nw::lyt::ArcResourceAccessor
{
public:
    // (inline in the constructor of ArcResAcc)
    ArcResourceAccessorVRAM() : m_Area(0x02010000) {}
    virtual ~ArcResourceAccessorVRAM();
    nw::lyt::TextureInfo LoadTexture(const char* name);
    nw::lyt::TextureInfo LoadTextureImage(const void* data, u32 size, u32 area);

    u32 m_Area;               // 0x13C the memory area of nngx (with flag bits 24-25)
    TexBufList m_TexBufList;  // 0x140
};
ASSERT_SIZE(ArcResourceAccessorVRAM, 0x14C);
} // namespace ssys::ma::lyt
