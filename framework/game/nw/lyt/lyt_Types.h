#pragma once

#include "types.h"
#include "nn/math/math_Vector2.h"

namespace nw::lyt {
class AnimationLink;
} // namespace nw::lyt

namespace nw::ut {
template <typename T, long TNodeOffset> class LinkList;
} // namespace nw::ut

namespace nw::lyt {
// the size of a pane
struct Size
{
    Size() : width(0.0f), height(0.0f) {}
    Size(f32 w, f32 h) : width(w), height(h) {}

    f32 width;  // 0x0
    f32 height; // 0x4
};

// the size of a texture in texels
struct TexSize
{
    TexSize() : width(0), height(0) {}
    TexSize(u16 w, u16 h) : width(w), height(h) {}

    u16 width;  // 0x0
    u16 height; // 0x2
};

// A loaded texture: the GL texture name (or, without GL textures, the VRAM address with the
// area in the low bits), its physical address and size.
struct TextureInfo
{
    TextureInfo() : texObject(0), physicalAddress(0), size(), realSize() {}

    u32 texObject;          // 0x00
    u32 physicalAddress;    // 0x04
    TexSize size;           // 0x08 the size of the image
    TexSize realSize;       // 0x0C the size of the texture (powers of two)
    u8 format;              // 0x10 TexFormat
};

typedef ut::LinkList<AnimationLink, 0> AnimationList;

// the transformation of texture coordinates
struct TexSRT
{
    TexSRT() = delete; // (the class is larger, only what is used is here)
    nn::math::VEC2 translate;   // 0x00
    f32 rotate;                 // 0x08 in degrees
    nn::math::VEC2 scale;       // 0x0C
};
ASSERT_SIZE(Size, 0x8);
ASSERT_SIZE(TexSize, 0x4);
ASSERT_SIZE(TextureInfo, 0x14);
} // namespace nw::lyt
