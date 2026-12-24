#pragma once

#include "types.h"

namespace nw::lyt {
struct TexSRT;

// The colors, textures and texture combiner of a pane. The parts live in one block of the layout memory: the texture
// maps, texture SRTs, texture coordinate generators, the alpha compare, the blend mode and the combiner stages (the
// counts in m_MemCap / m_MemNum).
class Material
{
public:
    Material() = delete; // (the class is larger, only what is used is here)
    TexSRT* GetTexSRTAry();
};
} // namespace nw::lyt
