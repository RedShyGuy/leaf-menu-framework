#pragma once

#include "types.h"
#include "nw/lyt/lyt_ResourceAccessor.h"
#include "nw/lyt/lyt_Types.h"

namespace nw::font {
class Font;
} // namespace nw::font

namespace nw::lyt {
struct FontRefLink;

// Fonts and textures are kept in lists.
class ArcResourceAccessor : public ::nw::lyt::ResourceAccessor
{
public:
    static const int ROOTPATH_MAX = 64;
    static const int NAME_MAX = 64;

    ArcResourceAccessor();
    virtual ~ArcResourceAccessor();
    virtual void* GetResource(u32 resType, const char* name, u32* pSize);
    virtual font::Font* GetFont(const char* name);
    virtual TextureInfo GetTexture(const char* name);

    // the archive (rootDirectory: the root of the resources in it); false if it is not valid
    bool Attach(void* pArchive, const char* rootDirectory);
    FontRefLink* RegistFont(const char* name, const font::Font* pFont);

    alignas(4) u8 m_ArcHandle[0x1C];                    // 0x004, DarcArchive
    void* m_pArchive;                           // 0x020
    alignas(4) u8 m_FontList[0xC];                 // 0x024, FontRefLinkList
    alignas(4) u8 m_TextureList[0xC];           // 0x030, TextureRefLinkList
    wchar_t m_ResRootDir[ROOTPATH_MAX];         // 0x03C
    wchar_t m_ResName[NAME_MAX];                // 0x0BC
};
ASSERT_SIZE(ArcResourceAccessor, 0x13C);
} // namespace nw::lyt
