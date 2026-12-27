#pragma once

#include "types.h"

namespace nw::lyt {
class TexMap;
struct TexSRT;

// The colors, textures and texture combiner of a pane. The parts live in one block of the layout memory: the texture
// maps, texture SRTs, texture coordinate generators, the alpha compare, the blend mode and the combiner stages (the
// counts in m_MemCap / m_MemNum).
class Material
{
public:
    Material() = delete; // (its constructor is not used here)
    virtual ~Material();

    TexSRT* GetTexSRTAry();
    TexMap* GetTexMapAry() { return static_cast<TexMap*>(m_pMem); }
    // the drawing of the pane is made new
    void SetCacheDirty() { m_Flag &= ~FLAG_CACHE_VALID; }

    enum Flag
    {
        FLAG_CACHE_VALID = 1 << 2,
    };

    alignas(4) u8 m_AnimList[0xC];  // 0x04, AnimationList
    alignas(4) u8 m_Colors[0x1C];   // 0x10, ut::Color8[7]
    u32 m_MemCap;                   // 0x2C
    u32 m_MemNum;                   // 0x30
    void* m_pMem;                   // 0x34
    char m_Name[21];                // 0x38
    u8 m_Flag;                      // 0x4D
};
ASSERT_SIZE(Material, 0x50);
} // namespace nw::lyt
