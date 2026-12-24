// The only code that is added to code.bin: it loads ModuleLeafMenu.cro the way RoModule of the game loads its modules
// (0x006B20F0). The call of Caution::Initialize in SystemTask::enter goes here (config/<title>/version.json).

#include "dDiagnose.h"
#include "nn/fs/CTR/MPCore/detail/fs_UserFileSystem.h"
#include "nn/fs/fs_Types.h"
#include "nn/os/detail/detail_Api.h"
#include "nn/os/os_MemoryBlockBase.h"
#include "nn/ro/ro_Module.h"
#include "Other/dCaution.h"
#include "sead/seadNew.h"

namespace {
using nn::fs::CTR::MPCore::detail::UserFileSystem;

// (LayeredFS takes the file from the SD card)
const wchar_t* const MODULE_FILE = L"rom:/ModuleLeafMenu.cro";
const u32 FIX_LEVEL = 1;
// the memory of our own for the module with its .data and .bss (--max-size in LeafMenu.cmake). The "changes" in
// version.json take it from the device memory and add it to the normal memory
const u32 OWN_MEMORY_SIZE = 0x40000;

inline u8* AllocateOwnMemory()
{
    // (in the current heap; the game keeps the block in a list, it is never freed)
    nn::os::MemoryBlockBase* block =
        new (NULL, alignof(nn::os::MemoryBlockBase), std::nothrow_t()) nn::os::MemoryBlockBase();
    if (block == NULL) {
        return NULL;
    }
    return reinterpret_cast<u8*>(nn::os::detail::AllocateFromMemoryBlockSpace(block, OWN_MEMORY_SIZE));
}

// the size of the module, 0 without the file (not with FileBase: the place of the patch is small)
inline u32 ReadModule(u8* memory, u32 size)
{
    void* file;
    if (UserFileSystem::TryOpenFile(&file, MODULE_FILE, nn::fs::OPEN_MODE_READ).IsFailure()) {
        return 0;
    }
    s32 readSize;
    if (UserFileSystem::TryReadFile(&readSize, file, 0, memory, size).IsFailure()) {
        readSize = 0;
    }
    UserFileSystem::CloseFile(file);
    return readSize;
}

inline void LoadModule()
{
    u8* memory = AllocateOwnMemory();
    if (memory == NULL) {
        leaf::Diagnose(leaf::DIAGNOSE_MODULE_BUFFER);
        return;
    }
    // (without the file the game runs as usual)
    const u32 moduleSize = ReadModule(memory, OWN_MEMORY_SIZE);
    if (moduleSize == 0) {
        leaf::Diagnose(leaf::DIAGNOSE_MODULE_FILE);
        return;
    }
    // .data and .bss go behind the module, which has whole pages
    nn::ro::SizeInfo info;
    nn::ro::Module::GetSizeInfo(&info, memory);
    if (info.m_BufferSize > OWN_MEMORY_SIZE - moduleSize) {
        leaf::Diagnose(leaf::DIAGNOSE_MODULE_BUFFER);
        return;
    }
    nn::ro::Module* module =
        nn::ro::Module::Load(memory, moduleSize, memory + moduleSize, info.m_BufferSize, true, FIX_LEVEL, 0);
    if (module == NULL) {
        leaf::Diagnose(leaf::DIAGNOSE_MODULE_LOAD);
        return;
    }
    module->DoInitialize();
}
} // namespace

extern "C" void LeafMenuLoader(Caution* caution)
{
    caution->Initialize();
    LoadModule();
}
