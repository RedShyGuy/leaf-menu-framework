#pragma once

#include "types.h"
#include "nw/lyt/lyt_Types.h"

namespace nw::font {
class Font;
} // namespace nw::font

namespace nw::lyt {
// the resource types
const u32 RESOURCE_TYPE_TEXTURE = 0x74696D67; // 'timg'

// Finds the files a layout needs (textures, fonts) and loads them.
class ResourceAccessor
{
public:
    ResourceAccessor();
    virtual ~ResourceAccessor();
    // the data of a file of the type (0: any) and its size; NULL if there is none
    virtual void* GetResource(u32 resType, const char* name, u32* pSize) = 0; // slot 0x08
    // the font of the name (loaded and kept)
    virtual font::Font* GetFont(const char* name) = 0; // slot 0x0C
    // the texture of the name (loaded and kept)
    virtual TextureInfo GetTexture(const char* name) = 0; // slot 0x10
    // the texture / font is loaded from the file of the name
    virtual TextureInfo LoadTexture(const char* name);
    virtual font::Font* LoadFont(const char* name);
};
} // namespace nw::lyt
