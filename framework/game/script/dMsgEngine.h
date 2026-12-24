#pragma once

#include "types.h"

namespace script {
// a tag of a message: 0x0E, group, index, size of the parameters in bytes, parameters
struct Tag
{
    static const char16 TAG_BEGIN = 0xE;

    static Tag GetTag(const char16* const* text);

    const char16* data;   // 0x00
    s32 group;            // 0x04 (none: 0x7FFFFFFF)
    s32 index;            // 0x08
    u32 paramSize;        // 0x0C in bytes
    const char16* args;   // 0x10
    u32 length;           // 0x14 in bytes, with the header
};
ASSERT_SIZE(Tag, 0x18);
} // namespace script
