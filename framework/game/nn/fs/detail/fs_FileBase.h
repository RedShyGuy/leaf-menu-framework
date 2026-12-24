#pragma once

#include "types.h"
#include "nn/Result.h"
#include "nn/dbg/dbg_Api.h"
#include "nn/fs/CTR/MPCore/detail/fs_UserFileSystem.h"
#include "nn/fs/detail/fs_FileBaseImpl.h"
#include "nn/fs/fs_Types.h"

namespace nn::fs::detail {
// An open file of the user file system: the IFile (as void*), the position and the size as last read. The streams
// contain one.
class FileBase : public ::nn::fs::detail::FileBaseImpl
{
public:
    FileBase() : mHandle(0), mPosition(0), mSize(0) {}
    ~FileBase() { Finalize(); }

    // inline (e.g. in nn::ubl)
    nn::Result TryInitialize(const wchar_t* path, u32 mode)
    {
        mSize = 0;
        mPosition = 0;
        return nn::fs::CTR::MPCore::detail::UserFileSystem::TryOpenFile(reinterpret_cast<void**>(&mHandle), path, mode);
    }

    // closes the file; written data must have been flushed (inline)
    void Finalize()
    {
        if (GetHandle() != 0) {
            if (mHandle & HANDLE_NOT_FLUSHED) {
                nndbgPanic();
            }
            nn::fs::CTR::MPCore::detail::UserFileSystem::CloseFile(GetHandle());
            mHandle = 0;
        }
    }

    nn::Result TryRead(s32* readSize, void* buffer, size_t size);
    nn::Result TryWrite(s32* writtenSize, const void* buffer, size_t size, bool flush);

protected:
    // bit 0 of mHandle: data was written without a flush
    static const uptr HANDLE_NOT_FLUSHED = 1;

    void* GetHandle() const { return reinterpret_cast<void*>(mHandle & ~HANDLE_NOT_FLUSHED); }

    uptr mHandle;               // 0x00, the IFile
    s64_align4 mPosition;       // 0x04
    mutable s64_align4 mSize;   // 0x0C
};
ASSERT_SIZE(FileBase, 0x14);
} // namespace nn::fs::detail
