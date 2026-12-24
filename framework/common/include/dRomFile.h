#pragma once

// The path of a file that we add to the rom. The default file device of the game first asks whether a file exists and
// does so by opening it as a directory, which LayeredFS does not redirect: it only finds files that the original game
// has. With the drive name the file is opened directly.
#define LEAF_ROM_FILE(path) "main://" path
