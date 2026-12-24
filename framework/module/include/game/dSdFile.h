#pragma once

#include "types.h"

namespace leaf {
namespace game {
// The files of the module on the SD card. They all lie in the folder sdmc:/leaf-menu; the card is only mounted during
// a call. name is the name of the file in the folder. Both block until they are done (use them for small files).

// true when size bytes were read
bool ReadSdFile(const wchar_t* name, void* buffer, u32 size);
// true when size bytes are written (the folder is made when it is missing)
bool WriteSdFile(const wchar_t* name, const void* buffer, u32 size);
} // namespace game
} // namespace leaf
