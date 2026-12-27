#pragma once

#include "types.h"

namespace leaf {
namespace game {
// A message file starts with one of these per language: where its message binary is.
struct LanguageEntry
{
    u32 offset;
    u32 size;
};
// the index of the language of the console in the message files
s32 GetLanguage();
} // namespace game
} // namespace leaf
