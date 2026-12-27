#pragma once

#include "types.h"

namespace script {
// a message file of the talk
struct TalkFile
{
    TalkFile() = delete; // (the class is larger, only what is used is here)
    // the language of the file per region
    static const u8 s_RegionLanguages[10];
};
// the letter for SoundMgr::SQueueSpeechChar
u16 CharToSpeechSound(u32 letter);
} // namespace script
