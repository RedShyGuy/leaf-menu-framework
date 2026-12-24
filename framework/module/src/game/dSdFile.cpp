#include "game/dSdFile.h"

#include "nn/fs/CTR/MPCore/detail/fs_UserFileSystem.h"
#include "nn/fs/detail/fs_FileBase.h"
#include "nn/fs/fs_Api.h"

namespace leaf {
namespace game {
namespace {
const char* const MOUNT_NAME = "leaf:";
const wchar_t* const FOLDER = L"leaf:/leaf-menu";
const u32 PATH_LENGTH = 64;

class ScopedSdMount
{
public:
    ScopedSdMount() : m_IsMounted(nn::fs::MountSdmc(MOUNT_NAME).IsSuccess()) {}
    ~ScopedSdMount()
    {
        if (m_IsMounted) {
            nn::fs::Unmount(MOUNT_NAME);
        }
    }

    bool IsMounted() const { return m_IsMounted; }

private:
    bool m_IsMounted;
};

struct Path
{
    explicit Path(const wchar_t* name)
    {
        u32 length = Append(0, FOLDER);
        length = Append(length, L"/");
        length = Append(length, name);
        text[length] = 0;
    }

    u32 Append(u32 length, const wchar_t* part)
    {
        while (*part != 0 && length < PATH_LENGTH - 1) {
            text[length++] = *part++;
        }
        return length;
    }

    wchar_t text[PATH_LENGTH];
};
} // namespace

bool ReadSdFile(const wchar_t* name, void* buffer, u32 size)
{
    ScopedSdMount mount;
    if (!mount.IsMounted()) {
        return false;
    }
    // (the file is closed before the card is unmounted)
    nn::fs::detail::FileBase file;
    if (file.TryInitialize(Path(name).text, nn::fs::OPEN_MODE_READ).IsFailure()) {
        return false;
    }
    s32 readSize = 0;
    return file.TryRead(&readSize, buffer, size).IsSuccess() && readSize == static_cast<s32>(size);
}

bool WriteSdFile(const wchar_t* name, const void* buffer, u32 size)
{
    ScopedSdMount mount;
    if (!mount.IsMounted()) {
        return false;
    }
    // (fails when the folder exists already)
    nn::fs::CTR::MPCore::detail::UserFileSystem::TryCreateDirectory(FOLDER);
    nn::fs::detail::FileBase file;
    if (file.TryInitialize(Path(name).text, nn::fs::OPEN_MODE_WRITE | nn::fs::OPEN_MODE_CREATE).IsFailure()) {
        return false;
    }
    s32 writtenSize = 0;
    return file.TryWrite(&writtenSize, buffer, size, true).IsSuccess() && writtenSize == static_cast<s32>(size);
}
} // namespace game
} // namespace leaf
