#include "game/dMessageFile.h"

#include "dRomFile.h"
#include "Other/dRegion.h"
#include "script/dStrMgr.h"
#include "script/dTalkSystem.h"
#include "sead/seadHeap.h"
#include "sead/seadNew.h"
#include "ssys/ma/dFileData.h"

namespace leaf {
namespace game {
namespace {
const s32 FILE_ALIGNMENT = 16;
const s32 LIST_ALIGNMENT = 4;
const s32 REGION_NUM = 10;

// the message binary of a language: the file starts with one of these per language
struct LanguageEntry
{
    u32 offset;
    u32 size;
};

// the message binary of the console's language as a list of its own (NULL: no memory)
script::StrMgr::File* CreateList(const char* name, const u8* file, sead::Heap* heap)
{
    const s32 region = GetRegion();
    const s32 language = static_cast<u32>(region) < REGION_NUM ? script::TalkFile::s_RegionLanguages[region] : 0;
    const LanguageEntry& entry = reinterpret_cast<const LanguageEntry*>(file)[language];

    // (the game deletes the list and frees the copy with m_pHeap)
    script::StrMgr::File* list = new (heap, LIST_ALIGNMENT) script::StrMgr::File();
    if (list == NULL) {
        return NULL;
    }
    list->m_pData = heap->tryAlloc(entry.size, FILE_ALIGNMENT);
    if (list->m_pData == NULL) {
        delete list;
        return NULL;
    }
    std::memcpy(list->m_pData, file + entry.offset, entry.size);
    list->m_Size = entry.size;
    list->m_pHeap = heap;
    list->m_Name.copy(sead::SafeStringBase<char>(name), -1);
    return list;
}
} // namespace

bool AddMessageFile(const char* name, sead::Heap* heap)
{
    script::StrMgr* strMgr = script::StrMgr::s_pInstance;
    if (strMgr == NULL || !strMgr->m_IsLoaded) {
        return false;
    }
    if (strMgr->m_Table.Find(name) != NULL) {
        return true;
    }
    sead::FixedSafeString<64> path;
    path.copy(sead::SafeStringBase<char>(LEAF_ROM_FILE("Script/Str/")), -1);
    path.append(sead::SafeStringBase<char>(name), -1);
    path.append(sead::SafeStringBase<char>(".umsbt"), -1);
    ssys::ma::FileData file;
    if (!file.Load(path.getCString(), heap, FILE_ALIGNMENT)) {
        return false;
    }
    script::StrMgr::File* list = CreateList(name, file.m_pData, heap);
    file.Unload();
    if (list == NULL) {
        return false;
    }
    strMgr->m_Table.m_CS.lock();
    strMgr->m_Table.m_Main.m_Files.PushBack(list);
    strMgr->m_Table.m_CS.unlock();
    return true;
}
} // namespace game
} // namespace leaf
