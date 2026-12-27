#pragma once

#include "types.h"
#include "nn/fs/detail/fs_FileBase.h"
#include "update/dUpdatePack.h"

namespace leaf {
namespace update {
// The files of an update on the SD card (luma/titles/<title ID>/...). First the new ones are written beside the old ones
// ("<file>.new") and read again, so a broken download or a full card changes nothing. Then Install only renames them.
//
// The last file of the list is the module. Install takes the old one away first and puts the new one there last: if the console
// loses its power in between, the game starts as the original one, because the loader and the hooks do nothing without it.
class UpdateFiles
{
public:
    explicit UpdateFiles(const Pack& pack);
    ~UpdateFiles();

    // false: there is no SD card
    bool IsMounted() const { return m_IsMounted; }

    // A new file: Create, Write for every part, then Finish, which compares what is on the card with the hash.
    // buffer: for reading
    bool Create(u32 index);
    bool Write(const void* data, u32 size);
    bool Finish(u32 index, void* buffer, u32 bufferSize);
    // The new files take the place of the old ones. false: everything is as before
    bool Install();
    // those that are not installed
    void DeleteNewFiles();

private:
    // moves the old file away
    bool Remove(u32 index);
    // moves the new file to its place
    bool Place(u32 index);
    void Restore();

    const Pack& m_Pack;
    nn::fs::detail::FileBase m_File;
    bool m_IsMounted;
    bool m_HasOld[Pack::FILE_MAX]; // the old file is moved away
    bool m_IsPlaced[Pack::FILE_MAX];
};
} // namespace update
} // namespace leaf
