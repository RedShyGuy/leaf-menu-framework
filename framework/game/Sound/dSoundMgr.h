#pragma once

#include "types.h"
#include "Sound/dSoundLabel.h"

class SoundMgr
{
public:
    SoundMgr() = delete; // (the class is larger, only what is used is here)
    // a checked system sound; the value of SetNextSoundValue goes into its sequence variable 15 (-1: none)
    static void PlaySound(SeID id, float pan = 0.0f);
};
