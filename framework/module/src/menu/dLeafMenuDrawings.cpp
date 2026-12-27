#include "menu/dLeafMenuDrawings.h"

#include "dDiagnose.h"
#include "game/dSdFile.h"
#include "menu/dLeafMenuFileName.h"
#include "nn/gx/gx_Api.h"
#include "sead/seadHeap.h"
#include "sead/seadHeapMgr.h"
#include "ssys/ma/dAllocator.h"
#include "ssys/ma/lyt/lyt_Api.h"

#include <cstddef>

namespace leaf {
namespace menu {
namespace {
const u32 MAGIC = 0x4349504C; // "LPIC"
const s32 SIZE = Catalog::PICTURE_SIZE;
const s32 TILE_SIZE = 8;
const s32 TEXTURE_ALIGNMENT = 0x80;
const u8 ALPHA_VISIBLE = 128;

const char* const EXTENSION = ".pic";

u32 To5Bits(u32 value)
{
    return (value * 31 + 127) / 255;
}

// The texels of a tile of 8x8 are in Z order: the bits of x and y in turn.
s32 GetTexelIndex(s32 x, s32 y)
{
    s32 index = (y / TILE_SIZE) * (SIZE / TILE_SIZE) + x / TILE_SIZE;
    for (s32 bit = TILE_SIZE / 2; bit > 0; bit /= 2) {
        index = index * 4 + ((y & bit) != 0 ? 2 : 0) + ((x & bit) != 0 ? 1 : 0);
    }
    return index;
}

sead::Heap* GetTextureHeap()
{
    return ssys::ma::lyt::GetDeviceAllocator()->m_pHeap;
}
} // namespace

const Entry* LeafMenuDrawings::s_pCompleteEntry = NULL;

LeafMenuDrawings::LeafMenuDrawings() : m_pEntry(NULL), m_pFile(NULL), m_Drawing(NONE), m_IsChanged(false) {}

u32 LeafMenuDrawings::GetFileSize() const
{
    return offsetof(File, textures) + m_pEntry->catalog->drawingNum * sizeof(m_pFile->textures[0]);
}

s32 LeafMenuDrawings::GetNum() const
{
    return m_pEntry->catalog->drawingNum + m_pEntry->catalog->changingNum;
}

u32 LeafMenuDrawings::GetChecksum() const
{
    return GetFileChecksum(m_pFile->states, reinterpret_cast<const u8*>(m_pFile) + GetFileSize());
}

void LeafMenuDrawings::Open(const Entry& entry)
{
    const Catalog& catalog = *entry.catalog;
    if (m_pFile != NULL || catalog.draw == NULL) {
        return;
    }
    m_pEntry = &entry;
    const u32 fileSize = GetFileSize();
    const u32 size = fileSize + catalog.changingNum * sizeof(m_pFile->textures[0]);
    m_pFile = static_cast<File*>(GetTextureHeap()->tryAlloc(size, TEXTURE_ALIGNMENT));
    if (m_pFile == NULL) {
        Diagnose(DIAGNOSE_MEMORY);
        return;
    }
    if (!game::ReadSdFile(LeafMenuFileName(entry, EXTENSION).text, m_pFile, fileSize) || m_pFile->magic != MAGIC ||
        m_pFile->version != catalog.drawingVersion || m_pFile->num != catalog.drawingNum ||
        m_pFile->checksum != GetChecksum()) {
        std::memset(m_pFile, 0, size);
        m_pFile->magic = MAGIC;
        m_pFile->version = catalog.drawingVersion;
        m_pFile->num = catalog.drawingNum;
    }
    if (FindMissing() == NONE) {
        s_pCompleteEntry = &entry;
    }
    nngxUpdateBuffer(m_pFile, size);
    sead::ScopedCurrentHeapSetter setter(ssys::ma::lyt::GetAllocator()->m_pHeap);
    for (s32 i = catalog.drawingNum; i < GetNum(); i++) {
        if (catalog.draw(i, m_Pixels)) {
            MakeTexture(i);
        }
    }
}

void LeafMenuDrawings::Close()
{
    if (m_pFile == NULL) {
        return;
    }
    EndDraw();
    if (m_IsChanged) {
        for (s32 i = 0; i < Catalog::DRAWING_MAX; i++) {
            if (i >= m_pFile->num || m_pFile->states[i] == DRAWING_FAILED) {
                m_pFile->states[i] = DRAWING_MISSING;
            }
        }
        m_pFile->checksum = GetChecksum();
        // (not saved: they are drawn again the next time)
        if (game::WriteSdFile(LeafMenuFileName(*m_pEntry, EXTENSION).text, m_pFile, GetFileSize()) && FindMissing() == NONE) {
            s_pCompleteEntry = m_pEntry;
        }
        m_IsChanged = false;
    }
    GetTextureHeap()->free(m_pFile);
    m_pFile = NULL;
}

void LeafMenuDrawings::EndDraw()
{
    m_Drawing = NONE;
    if (m_pEntry->catalog->endDraw != NULL) {
        m_pEntry->catalog->endDraw();
    }
}

s32 LeafMenuDrawings::FindMissing() const
{
    for (s32 i = 0; i < m_pEntry->catalog->drawingNum; i++) {
        if (m_pFile->states[i] == DRAWING_MISSING) {
            return i;
        }
    }
    return NONE;
}

const void* LeafMenuDrawings::GetTexture(s32 drawing) const
{
    return m_pFile != NULL && drawing >= 0 && drawing < GetNum() && m_pFile->states[drawing] == DRAWING_READY
               ? m_pFile->textures[drawing]
               : NULL;
}

s32 LeafMenuDrawings::Update(s32 wanted)
{
    if (m_pFile == NULL) {
        return NONE;
    }
    if (m_Drawing == NONE) {
        m_Drawing = wanted != NONE ? wanted : FindMissing();
        if (m_Drawing == NONE) {
            return NONE;
        }
    }
    sead::ScopedCurrentHeapSetter setter(ssys::ma::lyt::GetAllocator()->m_pHeap);
    if (!m_pEntry->catalog->draw(m_Drawing, m_Pixels)) {
        return NONE;
    }
    const s32 drawing = m_Drawing;
    MakeTexture(drawing);
    m_Drawing = NONE;
    if (FindMissing() == NONE) {
        EndDraw();
    }
    return drawing;
}

void LeafMenuDrawings::MakeTexture(s32 drawing)
{
    u16* texels = m_pFile->textures[drawing];
    bool isEmpty = true;
    for (s32 y = 0; y < SIZE; y++) {
        for (s32 x = 0; x < SIZE; x++) {
            const CatalogPixel& pixel = m_Pixels[y * SIZE + x];
            isEmpty = isEmpty && pixel.a < ALPHA_VISIBLE;
            texels[GetTexelIndex(x, y)] = To5Bits(pixel.r) << 11 | To5Bits(pixel.g) << 6 | To5Bits(pixel.b) << 1 |
                                          (pixel.a >= ALPHA_VISIBLE ? 1 : 0);
        }
    }
    m_pFile->states[drawing] = isEmpty ? DRAWING_FAILED : DRAWING_READY;
    m_IsChanged = m_IsChanged || (!isEmpty && drawing < m_pFile->num);
    nngxUpdateBuffer(texels, sizeof(m_pFile->textures[0]));
}
} // namespace menu
} // namespace leaf
