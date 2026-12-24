#pragma once

#include "types.h"
#include "script/dPhrase.h"

namespace script {
// the phrase of the ui messages
class UiPhrase : public ::script::Phrase
{
public:
    UiPhrase() = delete; // (the class is larger, only what is used is here)
};
} // namespace script
