#include "menu/dLeafMenuFavorites.h"

#include "game/dSdFile.h"
#include "leaf/dPlugin.h"
#include "menu/dLeafMenuFileName.h"

namespace leaf {
namespace menu {
namespace {
const u32 MAGIC = 0x5641464C; // "LFAV"
const char* const EXTENSION = ".fav";

bool HasThing(const Catalog& catalog, u16 item)
{
    for (s32 i = 0; i < catalog.groupNum; i++) {
        const CatalogGroup& group = catalog.groups[i];
        for (s32 j = 0; j < group.itemNum; j++) {
            if (group.items[j] == item && item != CATALOG_GAP) {
                return true;
            }
        }
    }
    return false;
}
} // namespace

u32 LeafMenuFavorites::GetChecksum() const
{
    return GetFileChecksum(&m_File.num, &m_File + 1);
}

void LeafMenuFavorites::Open(const Entry& entry)
{
    if (m_pEntry == &entry || !entry.catalog->hasFavorites) {
        return;
    }
    m_pEntry = &entry;
    if (!game::ReadSdFile(LeafMenuFileName(entry, EXTENSION).text, &m_File, sizeof(m_File)) || m_File.magic != MAGIC ||
        m_File.checksum != GetChecksum() || m_File.num < 0 || m_File.num > NUM_MAX) {
        std::memset(&m_File, 0, sizeof(m_File));
        return;
    }
    for (s32 i = m_File.num - 1; i >= 0; i--) {
        if (!HasThing(*entry.catalog, m_File.items[i])) {
            Remove(i);
        }
    }
}

void LeafMenuFavorites::Save()
{
    if (!m_IsChanged) {
        return;
    }
    m_File.magic = MAGIC;
    m_File.checksum = GetChecksum();
    if (!game::WriteSdFile(LeafMenuFileName(*m_pEntry, EXTENSION).text, &m_File, sizeof(m_File))) {
        ReportSaveError();
    }
    m_IsChanged = false;
}

s32 LeafMenuFavorites::Find(u16 item) const
{
    for (s32 i = 0; i < m_File.num; i++) {
        if (m_File.items[i] == item) {
            return i;
        }
    }
    return INDEX_NONE;
}

void LeafMenuFavorites::Remove(s32 index)
{
    m_File.num--;
    for (s32 i = index; i < m_File.num; i++) {
        m_File.items[i] = m_File.items[i + 1];
    }
}

bool LeafMenuFavorites::Toggle(u16 item)
{
    const s32 index = Find(item);
    if (index != INDEX_NONE) {
        Remove(index);
    } else if (m_File.num < NUM_MAX) {
        m_File.items[m_File.num++] = item;
    } else {
        return false;
    }
    m_IsChanged = true;
    return true;
}
} // namespace menu
} // namespace leaf
