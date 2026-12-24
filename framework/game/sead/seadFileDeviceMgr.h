#pragma once

#include "types.h"

namespace sead {
// The mounted file devices by drive name ("<drive>:<path>"; paths without a drive go to the default device).
class FileDeviceMgr
{
public:
    FileDeviceMgr() = delete; // (the class is larger, only what is used is here)
    // frees a buffer of tryLoad
    void unload(u8* data);

    static FileDeviceMgr* s_pInstance;
};
} // namespace sead
