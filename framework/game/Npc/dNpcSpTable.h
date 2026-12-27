#pragma once

#include "types.h"

// The special characters (Isabelle, Tom Nook, ...). The game reads the table at its start; the names are ours.
struct NpcSpTable
{
    struct Entry
    {
        u8 _0[2];
        u8 name;        // 0x2 the label of STR_SPNpc_name as a number
        u8 voice;       // 0x3 (SoundMgr::SSetSpeechVoices)
        s8 villager;    // 0x4 (-1: none)
        u8 footstep;    // 0x5
        u8 _6;
        char model[5];  // 0x7
    };
    ASSERT_SIZE(Entry, 0xC);
    static const u32 ENTRY_NUM = 72;

    u32 _0;
    Entry* entries; // 0x4 (NULL before it is read)
};
extern NpcSpTable g_NpcSpTable;
