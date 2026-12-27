#pragma once

#include "types.h"
#include "nw/lyt/lyt_Types.h"

namespace nw::lyt {
// A texture of a material with its wrap modes and filters, and the PICA register values made from them (Update).
class TexMap
{
public:
    TexMap() = delete; // (its constructor is not used here)

    void Update();
    void Set(const TextureInfo& textureInfo)
    {
        m_TexObject = textureInfo.texObject;
        m_PhysicalAddress = textureInfo.physicalAddress;
        m_Size = textureInfo.size;
        m_RealSize = textureInfo.realSize;
        m_Bits.format = textureInfo.format;
        Update();
    }

    struct Bits
    {
        u32 wrapS : 2;
        u32 wrapT : 2;
        u32 minFilter : 3;
        u32 magFilter : 1;
        u32 format : 4; // TexFormat
    };

    u32 m_TexObject;        // 0x00
    u32 m_PhysicalAddress;  // 0x04
    TexSize m_Size;         // 0x08
    TexSize m_RealSize;     // 0x0C
    Bits m_Bits;            // 0x10
    u32 m_ParamReg;         // 0x14
    u32 m_SizeReg;          // 0x18
    u32 m_FormatReg;        // 0x1C
};
ASSERT_SIZE(TexMap, 0x20);
} // namespace nw::lyt
