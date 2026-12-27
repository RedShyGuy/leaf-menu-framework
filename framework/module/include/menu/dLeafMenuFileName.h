#pragma once

#include "leaf/dPlugin.h"
#include "types.h"

namespace leaf {
namespace menu {
// The file of an entry on the SD card (game/dSdFile.h): <message file of the plugin>_<label of the entry><extension>
struct LeafMenuFileName
{
    LeafMenuFileName(const Entry& entry, const char* extension) : length(0)
    {
        Append(GetPlugin().messageFile);
        Append("_");
        Append(entry.label);
        Append(extension);
        text[length] = 0;
    }

    void Append(const char* part)
    {
        while (*part != 0 && length < LENGTH_MAX) {
            text[length++] = *part++;
        }
    }

    static const u32 LENGTH_MAX = 46; // (what a path has room for)
    u32 length;
    wchar_t text[LENGTH_MAX + 1];
};

// (FNV-1a, in words)
inline u32 GetFileChecksum(const void* begin, const void* end)
{
    u32 value = 0x811C9DC5;
    for (const u32* word = static_cast<const u32*>(begin); word < end; word++) {
        value = (value ^ *word) * 0x01000193;
    }
    return value;
}
} // namespace menu
} // namespace leaf
