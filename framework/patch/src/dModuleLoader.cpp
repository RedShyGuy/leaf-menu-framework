// The only code that is added to code.bin: it loads ModuleLeafMenu.cro the way RoModule of the game loads its modules
// (0x006B20F0). The call of Caution::Initialize in SystemTask::enter goes here (config/<title>/version.json).

#include "dDiagnose.h"
#include "dRomFile.h"
#include "nn/ro/ro_Module.h"
#include "Other/dCaution.h"
#include "Other/dHeapInit.h"
#include "sead/seadExpHeap.h"
#include "ssys/ma/dFileData.h"

namespace {
const s32 MODULE_ALIGNMENT = 0x1000;
const s32 BUFFER_ALIGNMENT = 8;
const u32 FIX_LEVEL = 1;

inline void LoadModule()
{
    sead::Heap* heap = HeapInit::s_pDLLHeap;
    ssys::ma::FileData file;
    // (without the file the game runs as usual)
    if (!file.Load(LEAF_ROM_FILE("ModuleLeafMenu.cro"), heap, MODULE_ALIGNMENT)) {
        leaf::Diagnose(leaf::DIAGNOSE_MODULE_FILE);
        return;
    }
    nn::ro::SizeInfo info;
    nn::ro::Module::GetSizeInfo(&info, file.m_pData);
    void* buffer = heap->tryAlloc(info.m_BufferSize, BUFFER_ALIGNMENT);
    if (buffer == NULL) {
        leaf::Diagnose(leaf::DIAGNOSE_MODULE_BUFFER);
        return;
    }
    nn::ro::Module* module = nn::ro::Module::Load(file.m_pData, file.m_Size, buffer, info.m_BufferSize, true, FIX_LEVEL, 0);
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
