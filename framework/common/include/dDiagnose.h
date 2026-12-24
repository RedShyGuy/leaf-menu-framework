#pragma once

// With the CMake option LEAF_DIAGNOSE a step that fails stops the game on purpose: the crash dump of Luma3DS then has
// DIAGNOSE_MAGIC in r0, the step in r1 and the last result of a system service in r2.
// Without the option nothing happens and the game goes on.

namespace leaf {
enum DiagnoseStep
{
    DIAGNOSE_MODULE_FILE = 1,   // ModuleLeafMenu.cro could not be loaded
    DIAGNOSE_MODULE_BUFFER = 2, // no memory for the module or its .data and .bss
    DIAGNOSE_MODULE_LOAD = 3,   // nn::ro refused the module (r2 tells why)
    DIAGNOSE_FONTS = 4,         // buttons pressed, but the fonts are not loaded
    DIAGNOSE_UI_MGR = 5,        // buttons pressed, but script::UiMgr is not there
    DIAGNOSE_MESSAGE = 6,       // buttons pressed, but the message file is not registered
    DIAGNOSE_MENU = 7,          // the process of the menu could not be made
    DIAGNOSE_SETTINGS = 8,      // the settings could not be saved on the SD card
    DIAGNOSE_LAYOUT = 9,        // the layout of the menu or the textures of the game for it could not be loaded
    DIAGNOSE_MEMORY = 10,       // the heap of the layouts is too full for a text of the menu or the keyboard
    DIAGNOSE_PROCESS_TABLE = 11, // no memory for the table of the processes
};

const unsigned int DIAGNOSE_MAGIC = 0x4C454146; // "LEAF"

inline void Diagnose(DiagnoseStep step)
{
#ifdef LEAF_DIAGNOSE
    // (the thread local region; the command buffer of the services is at 0x80, its second word is the result)
    const unsigned int* region;
    asm volatile("mrc p15, 0, %0, c13, c0, 3" : "=r"(region));
    register unsigned int r0 asm("r0") = DIAGNOSE_MAGIC;
    register unsigned int r1 asm("r1") = step;
    register unsigned int r2 asm("r2") = region[0x84 / 4];
    asm volatile("udf #0" : : "r"(r0), "r"(r1), "r"(r2));
#else
    static_cast<void>(step);
#endif
}
} // namespace leaf
