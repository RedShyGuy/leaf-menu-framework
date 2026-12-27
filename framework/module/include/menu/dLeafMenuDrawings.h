#pragma once

#include "leaf/dCatalog.h"
#include "types.h"

namespace leaf {
namespace menu {
// The pictures the project draws for a catalog, as textures. Drawing them takes seconds, so it is only done once: then they are
// in sdmc:/leaf-menu/<message file of the plugin>_<label of the catalog>.pic and all of them are read at once.
//
// Those that change (Catalog::ChangingDrawings) are not in the file: Open draws them.
//
// The menu already goes on with them while it is open, so the catalog has most of them when it is opened for the first time.
class LeafMenuDrawings
{
public:
    static const s32 NONE = CatalogPicture::NOT_DRAWN;

    LeafMenuDrawings();
    ~LeafMenuDrawings() { Close(); }

    // whether nothing is missing in the file (known after the first Open)
    static bool IsFileComplete(const Entry& entry) { return s_pCompleteEntry == &entry; }

    // reads the file of the catalog; without memory there are no drawings
    void Open(const Entry& entry);
    // writes the file if it has changed, and gives the memory back
    void Close();
    // Draws a bit more, in every frame. wanted: what comes next (NONE: any that is missing). Returns the drawing that has become
    // ready (NONE: none).
    s32 Update(s32 wanted);
    // a texture of 32x32, RGB5A1 (NULL: not ready)
    const void* GetTexture(s32 drawing) const;

private:
    enum DrawingState : u8
    {
        DRAWING_MISSING,
        DRAWING_READY,
        DRAWING_FAILED, // (it stayed empty: not in the file, so it is tried again the next time)
    };
    // (the first texture starts at its alignment)
    struct File
    {
        u32 magic;
        u32 version;  // Catalog::drawingVersion
        s32 num;
        u32 checksum; // of everything behind it
        alignas(16) DrawingState states[Catalog::DRAWING_MAX];
        alignas(0x80) u16 textures[1][Catalog::PICTURE_SIZE * Catalog::PICTURE_SIZE]; // (num, then those that change)
    };

    // (without those that change)
    u32 GetFileSize() const;
    // all of them
    s32 GetNum() const;
    u32 GetChecksum() const;
    s32 FindMissing() const;
    void MakeTexture(s32 drawing);
    // what the project needs for drawing
    void EndDraw();

    static const Entry* s_pCompleteEntry;

    const Entry* m_pEntry;
    File* m_pFile; // (NULL: not open)
    s32 m_Drawing; // what is being drawn
    bool m_IsChanged;
    CatalogPixel m_Pixels[Catalog::PICTURE_SIZE * Catalog::PICTURE_SIZE];
};
} // namespace menu
} // namespace leaf
