#pragma once

#include "types.h"

namespace leaf {
namespace settings {
// The settings of the plugin (Plugin::Settings) in sdmc:/leaf-menu/<message file of the plugin>.dat, so every project has
// its own. The settings of the menu itself are in LEAF_MENU.dat, for all projects.

struct MenuSettings
{
    // (0 is how it starts)
    u8 isInfoHidden;  // no texts about the entries on the upper screen
    u8 isPluginKnown; // the player has been told of the plugin that is loaded beside the menu
    u8 isUpdateIgnored; // it does not look for updates
};
extern MenuSettings g_MenuSettings;

// reads the files; the settings stay as they are when there is none or it is damaged
void Load();
// writes the files whose settings have changed since the last time; false: not saved (they hold until the game ends;
// the next call tries it again, and the menu tells it with TakeError)
bool SaveChanges();
// true, only once: something could not be saved since the last call
bool TakeError();
} // namespace settings
} // namespace leaf
