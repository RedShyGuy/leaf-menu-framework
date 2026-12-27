#pragma once

// The file system of the user API (nn::fs::FileInputStream etc.): paths "name:/..." are looked up
// in the archive table (RegisterArchive), files and directories are IFile / IDirectory objects
// passed as void*. All functions are static. Original file: fs_UserFileSystem.cpp (its static
// initializer __sti___21_fs_UserFileSystem_cpp also constructs the object heaps below).

#include "types.h"
#include "nn/Result.h"

namespace nn::fs::CTR::MPCore::detail {
class UserFileSystem
{
public:
    static nn::Result TryOpenFile(void** file, const wchar_t* path, u32 mode);
    static nn::Result TryCreateDirectory(const wchar_t* path);
    static nn::Result TryDeleteFile(const wchar_t* path);
    static nn::Result TryReadFile(s32* readSize, void* file, s64 offset, void* buffer, size_t size);
    static void CloseFile(void* file);
};
} // namespace nn::fs::CTR::MPCore::detail
