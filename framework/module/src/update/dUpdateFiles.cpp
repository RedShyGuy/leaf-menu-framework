#include "update/dUpdateFiles.h"

#include "bearssl.h"
#include "nn/fs/CTR/MPCore/detail/fs_FileServerArchive.h"
#include "nn/fs/CTR/MPCore/detail/fs_UserFileSystem.h"
#include "nn/fs/fs_Api.h"

namespace leaf {
namespace update {
namespace {
using nn::fs::CTR::MPCore::detail::UserFileSystem;

// (another name than in dSdFile.cpp: the settings can be saved meanwhile)
const char* const MOUNT_NAME = "leafup:";
const char* const FOLDER = "leafup:/luma/titles/";
// a file beside another one
const char* const SUFFIX_NONE = "";
const char* const SUFFIX_NEW = ".new";
const char* const SUFFIX_OLD = ".old";
const u32 PATH_SIZE = 160;

struct Path
{
    Path(const PackFile& file, const char* suffix) : length(0)
    {
        Append(FOLDER);
        Append(LeafTitleId);
        Append("/");
        Append(file.path);
        Append(suffix);
        text[length] = 0;
    }

    void Append(const char* part)
    {
        while (*part != 0 && length < PATH_SIZE - 1) {
            text[length++] = *part++;
        }
    }

    // without the name of the archive
    nn::fslow::LowPath GetLowPath() const
    {
        const u32 name = strlen(MOUNT_NAME);
        return {nn::fslow::LowPath::TYPE_WCHAR, text + name, (length - name + 1) * sizeof(wchar_t)};
    }

    wchar_t text[PATH_SIZE];
    u32 length;
};

bool Exists(const Path& path)
{
    nn::fs::detail::FileBase file;
    return file.TryInitialize(path.text, nn::fs::OPEN_MODE_READ).IsSuccess();
}

bool Rename(const Path& from, const Path& to)
{
    nn::fs::CTR::MPCore::detail::FileServerArchive* archive = nn::fs::CTR::MPCore::detail::FindArchive(from.text);
    return archive != NULL && archive->RenameFile(from.GetLowPath(), to.GetLowPath()).IsSuccess();
}

// all folders of a path (fails for those that are there)
void CreateFolders(Path path)
{
    const u32 first = strlen(FOLDER);
    for (u32 i = first; i < path.length; i++) {
        if (path.text[i] == '/') {
            path.text[i] = 0;
            UserFileSystem::TryCreateDirectory(path.text);
            path.text[i] = '/';
        }
    }
}
} // namespace

UpdateFiles::UpdateFiles(const Pack& pack) : m_Pack(pack), m_IsMounted(nn::fs::MountSdmc(MOUNT_NAME).IsSuccess())
{
    for (u32 i = 0; i < Pack::FILE_MAX; i++) {
        m_HasOld[i] = false;
        m_IsPlaced[i] = false;
    }
}

UpdateFiles::~UpdateFiles()
{
    m_File.Finalize();
    if (m_IsMounted) {
        nn::fs::Unmount(MOUNT_NAME);
    }
}

bool UpdateFiles::Create(u32 index)
{
    const Path path(m_Pack.files[index], SUFFIX_NEW);
    CreateFolders(path);
    // (a file that is there would keep its length)
    UserFileSystem::TryDeleteFile(path.text);
    return m_File.TryInitialize(path.text, nn::fs::OPEN_MODE_WRITE | nn::fs::OPEN_MODE_CREATE).IsSuccess();
}

bool UpdateFiles::Write(const void* data, u32 size)
{
    s32 writtenSize = 0;
    return m_File.TryWrite(&writtenSize, data, size, true).IsSuccess() && writtenSize == static_cast<s32>(size);
}

bool UpdateFiles::Finish(u32 index, void* buffer, u32 bufferSize)
{
    m_File.Finalize();
    const PackFile& file = m_Pack.files[index];
    if (m_File.TryInitialize(Path(file, SUFFIX_NEW).text, nn::fs::OPEN_MODE_READ).IsFailure()) {
        return false;
    }
    br_sha256_context context;
    br_sha256_init(&context);
    u32 size = 0;
    s32 readSize = 0;
    while (m_File.TryRead(&readSize, buffer, bufferSize).IsSuccess() && readSize > 0) {
        br_sha256_update(&context, buffer, readSize);
        size += readSize;
    }
    m_File.Finalize();
    u8 hash[br_sha256_SIZE];
    br_sha256_out(&context, hash);
    return size == file.size && std::memcmp(hash, file.hash, sizeof(hash)) == 0;
}

bool UpdateFiles::Install()
{
    const u32 module = m_Pack.header.fileNum - 1;
    bool isOk = Remove(module);
    for (u32 i = 0; i < module && isOk; i++) {
        isOk = Remove(i) && Place(i);
    }
    if (!isOk || !Place(module)) {
        Restore();
        return false;
    }
    for (u32 i = 0; i < m_Pack.header.fileNum; i++) {
        if (m_HasOld[i]) {
            UserFileSystem::TryDeleteFile(Path(m_Pack.files[i], SUFFIX_OLD).text);
        }
    }
    return true;
}

bool UpdateFiles::Remove(u32 index)
{
    const Path path(m_Pack.files[index], SUFFIX_NONE);
    const Path old(m_Pack.files[index], SUFFIX_OLD);
    if (!Exists(path)) {
        // (a file that is new in this version)
        return true;
    }
    UserFileSystem::TryDeleteFile(old.text);
    m_HasOld[index] = Rename(path, old);
    return m_HasOld[index];
}

bool UpdateFiles::Place(u32 index)
{
    m_IsPlaced[index] = Rename(Path(m_Pack.files[index], SUFFIX_NEW), Path(m_Pack.files[index], SUFFIX_NONE));
    return m_IsPlaced[index];
}

void UpdateFiles::Restore()
{
    // (the module is the last one here too)
    for (u32 i = 0; i < m_Pack.header.fileNum; i++) {
        const Path path(m_Pack.files[i], SUFFIX_NONE);
        if (m_IsPlaced[i]) {
            UserFileSystem::TryDeleteFile(path.text);
        }
        if (m_HasOld[i]) {
            Rename(Path(m_Pack.files[i], SUFFIX_OLD), path);
        }
    }
}

void UpdateFiles::DeleteNewFiles()
{
    // (an open file cannot be deleted)
    m_File.Finalize();
    for (u32 i = 0; i < m_Pack.header.fileNum; i++) {
        UserFileSystem::TryDeleteFile(Path(m_Pack.files[i], SUFFIX_NEW).text);
    }
}
} // namespace update
} // namespace leaf
