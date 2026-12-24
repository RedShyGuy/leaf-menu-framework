#include "menu/dLeafMenuTag.h"

#include "script/dMsgEngine.h"

namespace leaf {
namespace menu {
namespace tag {
namespace {
const char16* GetEnd(const script::Tag& tag)
{
    return tag.data + tag.length / sizeof(char16);
}
} // namespace

bool IsTag(const char16* text)
{
    return *text == script::Tag::TAG_BEGIN;
}

const char16* Next(const char16* text)
{
    if (!IsTag(text)) {
        return text + 1;
    }
    const script::Tag tag = script::Tag::GetTag(&text);
    const char16* end = GetEnd(tag);
    const bool isRuby = tag.group == 0 && tag.index == 0;
    // (the first parameter: the size of the word in bytes)
    return isRuby ? end + tag.args[0] / sizeof(char16) : end;
}

s32 GetLength(const char16* text)
{
    const char16* end = text;
    while (*end != 0) {
        end = Next(end);
    }
    return end - text;
}

void Remove(char16* text)
{
    const char16* source = text;
    while (*source != 0) {
        if (IsTag(source)) {
            source = GetEnd(script::Tag::GetTag(&source));
        } else {
            *text++ = *source++;
        }
    }
    *text = 0;
}
} // namespace tag
} // namespace menu
} // namespace leaf
