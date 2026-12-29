# leaf-menu-framework

Make your own mod menu for **Animal Crossing: New Leaf - Welcome amiibo** (3DS). The menu runs inside the game and uses its
windows, fonts, sounds and keyboard, so it looks like a part of it.

You write a list of entries and what they do. The framework does the rest, up to the finished .zip for the SD card.

## What it can do

| building block | the player sees |
|---|---|
| `Switch` | off or on |
| `Choice` | a list to pick one value from |
| `Number` | the number pad of the game |
| `Text` | the keyboard of the game, with your title and one of 38 pictures |
| `Button` | starts something; it can ask first and show a message (info, warning, error) |
| `OpenCatalog` | many things as pictures, in groups and with a search; with favorites and a window for building, if you want |
| `OpenPainter` | a square on the ground that paints with up to five values, e.g. the grass |
| `Folder` | a page with more entries, up to 8 deep |

- **Help texts** on the upper screen for every entry
- **Settings are saved** on the SD card, in a file of their own
- **7 languages:** English, Spanish, French, Italian, German, Japanese (with readings above the kanji) and Korean
- **All 8 versions of the game** in one .zip: America, Europe, Japan and Korea, each with update 1.5 and as *Welcome amiibo*
- **The title screen shows** that the menu is there: its name and version, below left
- **A message at the start** advises against another plugin (.3gx) that runs at the same time
- **Updates itself**, if you want: the menu finds your new release on GitHub and installs it
- **Works everywhere** the game lets you open a menu, also online
- **Easy to install:** unpack the .zip to the SD card and turn on *Enable game patching* in Luma3DS

## Build

You need [devkitARM](https://devkitpro.org), [CMake](https://cmake.org) 3.24 or newer, [Ninja](https://ninja-build.org) and
[Python](https://www.python.org) 3. No file of the game is needed.

```
cmake --preset default
cmake --build --preset default
```

This makes the test menu, `build/default/leaf-testmenu-1.1.0.zip`. It has every building block once and changes nothing in the
game. In the game, **SELECT** opens the menu, or the window with pictures again if everything was closed from there.

If a menu does not start, build with the preset `diagnose` instead of `default`: the game then stops with a crash dump at the
step that failed.

## Your own menu

Make a folder with these three files. (Or copy [testmenu](testmenu) and look at how it does things.)

`CMakeLists.txt`

```cmake
cmake_minimum_required(VERSION 3.24)

# the framework: from the folder beside this one, or else its release from GitHub
set(LEAF_FRAMEWORK_VERSION 1.1.0)
set(LEAF_FRAMEWORK "${CMAKE_CURRENT_SOURCE_DIR}/../leaf-menu-framework")
if(NOT EXISTS "${LEAF_FRAMEWORK}")
    include(FetchContent)
    FetchContent_Declare(leaf_framework SOURCE_SUBDIR none
        URL "https://github.com/RedShyGuy/leaf-menu-framework/archive/refs/tags/v${LEAF_FRAMEWORK_VERSION}.zip")
    FetchContent_MakeAvailable(leaf_framework)
    set(LEAF_FRAMEWORK "${leaf_framework_SOURCE_DIR}")
endif()
set(CMAKE_TOOLCHAIN_FILE "${LEAF_FRAMEWORK}/framework/cmake/toolchains/devkitarm.cmake")
project(my-menu VERSION 1.0.0 LANGUAGES CXX ASM)

add_subdirectory("${LEAF_FRAMEWORK}/framework" framework)
leaf_require_framework(${LEAF_FRAMEWORK_VERSION})
leaf_add_menu(my-menu
    VERSION ${PROJECT_VERSION}
    SOURCES src/dMyMenu.cpp
    MESSAGES assets/Str/MY_MENU.json)
```

`src/dMyMenu.cpp`

```cpp
#include "leaf/dPlugin.h"

// saved by the framework
struct Settings
{
    s32 lucky;
    u8 isMoon;
};
Settings g_Settings;

void UpdateMoon() { /* called in every frame while the switch is on */ }
leaf::Message Jump() { return leaf::Info("Jump_Done"); }

constexpr leaf::Entry FUN_ENTRIES[] = {
    leaf::Switch("Moon", &g_Settings.isMoon).EachFrame(UpdateMoon).Help("Moon_Help"),
    leaf::Button("Jump", Jump),
};
constexpr leaf::Entry ENTRIES[] = {
    leaf::Number("Lucky", 777, &g_Settings.lucky),
    leaf::Folder("Fun", FUN_ENTRIES),
};

constexpr leaf::Plugin PLUGIN = leaf::Plugin("MY_MENU", "Title", ENTRIES).Settings(&g_Settings);
const leaf::Plugin& leaf::GetPlugin() { return PLUGIN; }
```

`assets/Str/MY_MENU.json` has the texts. The code only uses their names. A language that is missing is shown in English.

```json
{
    "Title": {"en": "My Menu", "de": "Mein Menü"},
    "Lucky": {"en": "Lucky Number", "de": "Glückszahl"},
    "Fun": {"en": "Fun", "de": "Spaß"},
    "Moon": {"en": "Moon", "de": "Mond"},
    "Moon_Help": {"en": "You jump higher.", "de": "Du springst höher."},
    "Jump": {"en": "Jump", "de": "Springen"},
    "Jump_Done": {"en": "Up you go!", "de": "Und hoch!"}
}
```

Then build it: `cmake -S . -B build -G Ninja` and `cmake --build build`. The result is `build/my-menu-1.0.0.zip`.

You do not have to download the framework yourself: CMake gets the release you name in `LEAF_FRAMEWORK_VERSION`. If the
repository lies beside your project, that folder is used instead, and `leaf_require_framework` checks that its version fits.

Versions: the last number goes up for fixes, the middle one for new features. Below 1.0 the middle one can also mean that a menu
has to be adapted, from 1.0 on only the first one does.

Everything an entry can do is explained in [dEntry.h](framework/api/include/leaf/dEntry.h),
[dCatalog.h](framework/api/include/leaf/dCatalog.h), [dPainter.h](framework/api/include/leaf/dPainter.h) and [dPlugin.h](framework/api/include/leaf/dPlugin.h).

- A button can ask first (`leaf::Question`), open a list (`leaf::Pick`), let somebody of the game talk (`leaf::Say`), close the
  menu (`leaf::Close`) or open one of the game (`leaf::OpenGameMenu`). One can lead to the next. A switch, a choice and a number can
  do the same when the player changes them.
- `Protection(folder)` in the plugin puts a shield on the first page. It opens the folder and warns while one of its switches is
  off.
- `EachFrame` also runs before the town is loaded: check the pointers of the game for `NULL`.
- Add new settings at the end of the structure. 0 should mean "as in the original game".
- Only one menu can be on the SD card at a time.

## Updates

Your menu can look for a new release on GitHub when the title screen comes. It asks the player, downloads the files and restarts
the game. The files are signed, so nobody but you can make an update for your menu.

1. Make a key once, **outside of your repository**:

   ```
   openssl genrsa -out private.pem 2048
   openssl rsa -in private.pem -pubout -out update_key.pem
   ```

   `update_key.pem` belongs to your project. Never give `private.pem` to anybody, and keep a copy of it: without it, the menus out
   there take no update any more.
2. Tell `leaf_add_menu` about it. The repository has to be public, and the version needs three numbers.

   ```cmake
   UPDATE_REPOSITORY you/my-menu
   UPDATE_KEY config/update_key.pem
   ```
3. For a release, raise the version and build with `-DLEAF_SIGNING_KEY=<path of private.pem>`. This makes the folder `release` in the
   build folder. Create a release with the tag `v<version>` on GitHub and add **all** files of the folder to it.

[dUpdate.h](framework/api/include/leaf/dUpdate.h) has a switch for your menu that turns the search off. An update puts the new files
in their place, but it does not delete files that your menu no longer has. The updates need about 36 KB of the 256 KB for the
menu; without `UPDATE_REPOSITORY` they take nothing.

## Functions of the game

To change something in the game, call its functions:

1. **Declare** the function in a header. [framework/game](framework/game) has the headers the menu itself uses. Put your own in a
   folder of your project and add it with `INCLUDES`; if both have a header, yours is taken.
2. **Add its address** for each version of the game: `CONFIG config` in `leaf_add_menu`, and a file
   `config/<title ID>/symbols.txt` with lines like `002FBA40 _Z18SvGetCurrentPlayerv`. If one is missing, the build stops and
   tells you its name.

If a function of the game has to do something else, a function of yours can be called instead: `config/<title ID>/hooks.json` and
[dHook.h](framework/api/include/leaf/dHook.h). That is the last resort.

A wrong address crashes the game, so check each one. To build for one version only while you try things:
`-DLEAF_TITLES=0004000000086300`.

| | with update 1.5 | *Welcome amiibo* |
|---|---|---|
| America | `0004000000086300` | `0004000000198E00` |
| Europe | `0004000000086400` | `0004000000198F00` |
| Japan | `0004000000086200` | `0004000000198D00` |
| Korea | `0004000000086500` | `0004000000199000` |

## Folders

| | |
|---|---|
| `framework/api` | the interface for your menu |
| `framework/module` | the menu itself, a module of the game (`ModuleLeafMenu.cro`) |
| `framework/patch` | the small loader in the game that loads it (`code.ips`) |
| `framework/game` | headers of the game, only what is needed |
| `framework/config` | what differs between the versions of the game |
| `framework/assets` | texts and windows of the menu |
| `framework/bearssl` | the parts of [BearSSL](https://bearssl.org) for the updates (MIT license) |
| `framework/tools` | scripts the build uses: `module.py` for the code, `assets.py` for texts and windows, `update.py` for updates |
| `testmenu` | the test menu |

No file of Nintendo is in this repository or in the .zip.

*Developed with AI **assistance**. Designed, thoroughly reviewed and tested by me.*
