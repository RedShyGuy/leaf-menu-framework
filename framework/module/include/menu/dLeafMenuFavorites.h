#pragma once

#include "leaf/dCatalog.h"
#include "types.h"

namespace leaf {
namespace menu {
// The things of a catalog the player has marked (Catalog::Favorites), in the order in which they were marked. They are in
// sdmc:/leaf-menu/<message file of the plugin>_<label of the catalog>.fav.
class LeafMenuFavorites
{
public:
    static const s32 NUM_MAX = 105; // (15 rows)

    LeafMenuFavorites() : m_pEntry(NULL), m_IsChanged(false) { m_File.num = 0; }

    // reads the file, without the things the catalog no longer has
    void Open(const Entry& entry);
    // writes the file if something has changed
    void Save();

    s32 GetNum() const { return m_File.num; }
    u16 Get(s32 index) const { return m_File.items[index]; }
    bool Contains(u16 item) const { return Find(item) != INDEX_NONE; }
    // marks the thing, or not any more; false: there is no room
    bool Toggle(u16 item);

private:
    static const s32 INDEX_NONE = -1;
    struct File
    {
        u32 magic;
        u32 checksum; // of everything behind it
        s32 num;
        u16 items[NUM_MAX + 1]; // (whole words)
    };

    s32 Find(u16 item) const;
    u32 GetChecksum() const;
    void Remove(s32 index);

    const Entry* m_pEntry; // (NULL: not open)
    File m_File;
    bool m_IsChanged;
};
} // namespace menu
} // namespace leaf
