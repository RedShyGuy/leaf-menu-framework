#pragma once

#include "types.h"
#include "leaf/dEntry.h"

namespace leaf {
const u32 SETTINGS_SIZE_MAX = 0x100;

// What a project gives the framework. This header is all a project needs, with the headers of the game:
//
//     constexpr leaf::Plugin PLUGIN = leaf::Plugin("MY_CHEATS", "Title", ENTRIES).Settings(&g_Settings);
//     const leaf::Plugin& leaf::GetPlugin() { return PLUGIN; }
struct Plugin
{
    // messageFile: the file with the texts (assets/Str/<name>.json); the settings file has its name too
    // titleLabel, entries: the first page of the menu
    template <u32 N>
    constexpr Plugin(const char* messageFile, const char* titleLabel, const Entry (&entries)[N])
        : messageFile(messageFile), root(Folder(titleLabel, entries))
    {
    }

    // The settings: a structure without pointers. The framework loads it before OnStart and saves it whenever an entry has
    // changed it. New members go to the end: they are 0 when the file is older, so 0 has to mean "as in the original
    // game".
    template <typename T>
    constexpr Plugin Settings(T* data) const
    {
        static_assert(sizeof(T) <= SETTINGS_SIZE_MAX, "the settings are too large");
        static_assert(__is_trivially_copyable(T), "the settings have to be plain data");
        Plugin plugin = *this;
        plugin.settings = data;
        plugin.settingsSize = sizeof(T);
        return plugin;
    }
    // A page of switches that protect the player. It belongs to no cheat, so a button with a shield opens it from the first page;
    // the shield warns while one of the switches is off. folder: leaf::Folder("Protection", ENTRIES)
    constexpr Plugin Protection(const Entry& folder) const
    {
        Plugin plugin = *this;
        plugin.protection = folder;
        return plugin;
    }
    // called once when the game starts
    constexpr Plugin OnStart(void (*function)()) const
    {
        Plugin plugin = *this;
        plugin.onStart = function;
        return plugin;
    }
    // called in every frame from then on (what belongs to one entry: Entry::EachFrame)
    constexpr Plugin OnFrame(void (*function)()) const
    {
        Plugin plugin = *this;
        plugin.onFrame = function;
        return plugin;
    }

    // --- for the framework
    const char* messageFile;
    Entry root;
    Entry protection; // (without entries: there is none)
    void* settings = NULL;
    u32 settingsSize = 0;
    void (*onStart)() = NULL;
    void (*onFrame)() = NULL;
};

// every project defines this once
const Plugin& GetPlugin();

// Shows the player a message that something could not be saved. The framework does it for the settings; this is
// for projects with files of their own (call it from the function of an entry).
void ReportSaveError();
} // namespace leaf
