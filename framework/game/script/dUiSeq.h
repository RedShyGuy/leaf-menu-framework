#pragma once

#include "types.h"

namespace script {
class IWord;

// writes the texts of the user interface with their inserted words
class UiSeq
{
public:
    UiSeq() = delete; // (the class is larger, only what is used is here)
    // writes text with its inserted words into word; true: it fitted
    bool Run(IWord* word, const IWord* text, u32 isColored);
};
} // namespace script
