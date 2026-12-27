#pragma once

#include "types.h"
#include "nw/lyt/lyt_ResourceAccessor.h"
#include "ssys/ma/lyt/dArcResAccReader.h"

namespace leaf {
namespace game {
// The resources of a layout. One of ours is in our archive, its textures are in archives of the game; an archive of the game
// has both. The fonts are the ones the game has loaded. It has to live longer than the layouts built with it.
class LayoutFile : public nw::lyt::ResourceAccessor
{
public:
    enum State
    {
        STATE_LOADING,
        STATE_READY,
        STATE_ERROR,
    };
    static const u32 TEXTURE_ARCHIVE_MAX = 6;

    LayoutFile() : m_CopyFrame(0), m_IsReady(false) {}

    // loads path (ours: LEAF_ROM_FILE) and the archives of the game with the textures (up to the first NULL); call it until
    // it is no longer loading
    State Read(const char* path, const char* const (&textureArchives)[TEXTURE_ARCHIVE_MAX]);
    // The layouts of this file are built: their textures are in the VRAM now, and the archives of the game only take the
    // memory that the texts need. Call it in every frame until it is true, then make the texts.
    bool FreeTextureArchives();
    // A texture of the archive itself that is used where it lies: it takes no VRAM, and the file has to stay
    // (physicalAddress 0: there is none).
    nw::lyt::TextureInfo GetOwnTexture(const char* name);
    // for Layout::m_pArcReader
    ssys::ma::lyt::ArcResAccReader* GetReader() { return &m_Reader; }

    virtual void* GetResource(u32 resType, const char* name, u32* pSize);
    virtual nw::font::Font* GetFont(const char* name);
    virtual nw::lyt::TextureInfo GetTexture(const char* name);

private:
    ssys::ma::lyt::ArcResAccReader m_Reader;
    ssys::ma::lyt::ArcResAccReader m_Textures[TEXTURE_ARCHIVE_MAX];
    s32 m_CopyFrame;
    bool m_IsReady;
};
} // namespace game
} // namespace leaf
