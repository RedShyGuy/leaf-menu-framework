#include "game/dLayoutFile.h"

#include "font/dMgr.h"
#include "ssys/ma/dAllocator.h"
#include "ssys/ma/lyt/lyt_Api.h"

namespace leaf {
namespace game {
namespace {
// The graphics chip copies the textures with the next frames that are drawn (2 would do, the fast game speed can calculate
// twice for each).
const s32 COPY_FRAMES = 8;
// the memory area of nngx for a texture that is not copied (ArcResourceAccessorVRAM)
const u32 AREA_IN_PLACE = 0x02010000;

void RegistFont(ssys::ma::lyt::ArcResAccReader* reader, font::FontID kind)
{
    const font::Mgr* fonts = font::Mgr::s_pInstance;
    reader->GetResourceAccessorVRAM()->RegistFont(fonts->GetFontName(kind)->getCString(), fonts->GetFont(kind));
}

// ArcResAccReader::ReadArc, but a file that is missing is an error instead of a crash
LayoutFile::State ReadArchive(ssys::ma::lyt::ArcResAccReader* reader, const char* path)
{
    typedef ssys::ma::lyt::ArcResAccReader Reader;
    if (reader->GetArc() != NULL) {
        return LayoutFile::STATE_READY;
    }
    ssys::ma::LoadSplit& file = reader->m_LoadSplit;
    if (!file.Read(sead::SafeStringBase<char>(path), ssys::ma::lyt::GetDeviceAllocator()->m_pHeap,
                   Reader::s_DefaultAlignment, Reader::s_DefaultChunkSize)) {
        return LayoutFile::STATE_LOADING;
    }
    if (!file.IsSucceeded() || !reader->SetArc(file.m_pData)) {
        return LayoutFile::STATE_ERROR;
    }
    return LayoutFile::STATE_READY;
}
} // namespace

LayoutFile::State LayoutFile::Read(const char* path, const char* const (&textureArchives)[TEXTURE_ARCHIVE_MAX])
{
    if (m_IsReady) {
        return STATE_READY;
    }
    State state = ReadArchive(&m_Reader, path);
    for (u32 i = 0; i < TEXTURE_ARCHIVE_MAX && textureArchives[i] != NULL; i++) {
        const State textureState = ReadArchive(&m_Textures[i], textureArchives[i]);
        if (state == STATE_READY || textureState == STATE_ERROR) {
            state = textureState;
        }
    }
    if (state != STATE_READY) {
        return state;
    }
    RegistFont(&m_Reader, font::GARDEN_MSG_16);
    RegistFont(&m_Reader, font::GARDEN_RUBY);
    // (the layouts take everything from the accessor of their reader)
    m_Reader.m_pResourceAccessor = this;
    m_IsReady = true;
    return STATE_READY;
}

bool LayoutFile::FreeTextureArchives()
{
    if (m_CopyFrame < COPY_FRAMES) {
        m_CopyFrame++;
        return false;
    }
    for (u32 i = 0; i < TEXTURE_ARCHIVE_MAX; i++) {
        // (the textures in the VRAM stay until the end of the reader)
        if (m_Textures[i].GetArc() != NULL) {
            m_Textures[i].Clear();
        }
    }
    return true;
}

nw::lyt::TextureInfo LayoutFile::GetOwnTexture(const char* name)
{
    u32 size = 0;
    ssys::ma::lyt::ArcResourceAccessorVRAM& accessor = m_Reader.m_ArcResourceAccessor;
    const void* data = accessor.GetResource(nw::lyt::RESOURCE_TYPE_TEXTURE, name, &size);
    return data != NULL ? accessor.LoadTextureImage(data, size, AREA_IN_PLACE) : nw::lyt::TextureInfo();
}

void* LayoutFile::GetResource(u32 resType, const char* name, u32* pSize)
{
    return m_Reader.m_ArcResourceAccessor.GetResource(resType, name, pSize);
}

nw::font::Font* LayoutFile::GetFont(const char* name)
{
    return m_Reader.m_ArcResourceAccessor.GetFont(name);
}

nw::lyt::TextureInfo LayoutFile::GetTexture(const char* name)
{
    for (u32 i = 0; i < TEXTURE_ARCHIVE_MAX; i++) {
        if (m_Textures[i].GetArc() == NULL) {
            continue;
        }
        ssys::ma::lyt::ArcResourceAccessorVRAM& accessor = m_Textures[i].m_ArcResourceAccessor;
        if (accessor.GetResource(nw::lyt::RESOURCE_TYPE_TEXTURE, name, NULL) != NULL) {
            return accessor.GetTexture(name);
        }
    }
    // (an archive of the game has its textures itself)
    ssys::ma::lyt::ArcResourceAccessorVRAM& accessor = m_Reader.m_ArcResourceAccessor;
    if (accessor.GetResource(nw::lyt::RESOURCE_TYPE_TEXTURE, name, NULL) != NULL) {
        return accessor.GetTexture(name);
    }
    return nw::lyt::TextureInfo();
}
} // namespace game
} // namespace leaf
