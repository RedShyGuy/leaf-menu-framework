#pragma once

#include "types.h"
#include "Sound/dSoundLabel.h"
#include "sead/seadCheckedArray.h"

class SoundMgr
{
public:
    SoundMgr() = delete; // (the class is larger, only what is used is here)
    // a checked system sound; the value of SetNextSoundValue goes into its sequence variable 15 (-1: none)
    static void PlaySound(SeID id, float pan = 0.0f);
    // the speech of the characters: the voices of up to 4 speakers (0: none), the mood (0 to 5), the frames of a letter
    // (1 to 5), then letter by letter (script::CharToSpeechSound; level: the loudness, 100 is normal)
    static void SSetSpeechVoices(const sead::CheckedArray<u8, 4>& voices);
    static void SSetSpeechMood(u32 mood);
    static void SSetSpeechCharFrames(u32 frames);
    static void SQueueSpeechChar(u16 letter, s32 level);
};
