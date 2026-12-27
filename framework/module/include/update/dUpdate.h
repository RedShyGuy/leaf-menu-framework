#pragma once

#include "types.h"

namespace leaf {
namespace update {
// The updates of a project (leaf_add_menu with UPDATE_REPOSITORY): when the title screen comes, it asks GitHub in the
// background for the newest release. If that is newer, BsLeafUpdate asks the player, and the files of this version of the
// game are downloaded, checked (dUpdatePack.h) and put in the place of the old ones (dUpdateFiles.h). Then the game starts
// anew.
//
// Without UPDATE_REPOSITORY nothing calls Run (tools/update.py), so the linker leaves the whole network code out.

// what the project gives (tools/update.py makes it)
struct Source
{
    static const u32 KEY_SIZE = 256;

    const char* repository; // "owner/name" on GitHub
    const char* version;    // that is installed, "1.2.3"
    u8 key[KEY_SIZE];       // the public key of the releases (RSA; the exponent is 65537)
};

enum State
{
    STATE_IDLE,
    STATE_CHECKING,
    STATE_FOUND,       // there is a new version: the player is asked
    STATE_LOADING,     // Cancel is possible
    STATE_INSTALLING,  // the files are swapped
    STATE_INSTALLED,   // the game has to start anew
    STATE_FAILED,      // nothing has changed
    STATE_OVER,        // nothing new, or the player does not want it
};

const u32 VERSION_SIZE = 16; // "1.2.3" with its end

// called in every frame (made for every project)
void Update();
void Run(const Source& source);
// the game ends: a download is cancelled, and its thread is over after this
void End();

State GetState();
// of the new release
const char* GetVersion();
s32 GetPercent();
// STATE_FOUND: the answer of the player
void Accept();
void Decline();
// STATE_LOADING: ends in STATE_OVER soon (or in STATE_INSTALLED, when it was too late)
void Cancel();
} // namespace update
} // namespace leaf
