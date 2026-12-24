#pragma once

#include "types.h"
#include "nw/ut/internal/ut_LinkListImpl.h"
#include "nw/ut/ut_LinkList.h"
#include "script/dLoader.h"
#include "sead/seadCriticalSection.h"
#include "sead/seadFixedSafeString.h"

namespace sead {
class Heap;
} // namespace sead

namespace script {
// The manager of the string lists of the scripts (Script/Str/<name>.umsbt): the one of the console is copied into a
// heap and read with libms under a lock. The lists of the main group are loaded once (StrMgr::Load), the lists of the
// scene group depending on the scene (LoadScene).
class StrMgr
{
public:
    struct File
    {
        File() : m_Loader(true), m_pHeap(NULL), m_pData(NULL), m_Size(0) {}

        Loader m_Loader;                  // 0x000
        sead::FixedSafeString<32> m_Name; // 0x100
        sead::FixedSafeString<64> m_Path; // 0x12C
        sead::Heap* m_pHeap;              // 0x178 the heap of the copy
        void* m_pData;                    // 0x17C the copy of the message binary of the language
        u32 m_Size;                       // 0x180
        nw::ut::LinkListNode m_Node;      // 0x184
    };
    typedef nw::ut::LinkList<File, 0x184> FileList;

    // the lists that are always loaded (mask 0)
    struct MainGroup
    {
        MainGroup() : m_State(0), m_pTempHeap(NULL) {}

        u8 m_State;              // 0x00 0 start, 1 add, 2 heap, 3 load, 4 loaded, 5 done
        FileList m_Files;        // 0x04
        sead::Heap* m_pTempHeap; // 0x10 the heap of the file loads
    };

    // the lists of the scene (mask bits; 1 item search in the Nookling stores, 2 the minigames, 4 island, 8 its panes,
    // 0x10..0x80 the staff list of the region at Club LOL's live show, 0x100 the island shack, 0x200 the RVs)
    struct SceneGroup
    {
        SceneGroup() : m_State(0), m_Mask(0), m_pTempHeap(NULL) {}

        u8 m_State;              // 0x00 as MainGroup
        FileList m_Files;        // 0x04
        u32 m_Mask;              // 0x10
        sead::Heap* m_pTempHeap; // 0x14
    };

    // the groups under their lock
    struct Table
    {
        // the list of the name (the main group first)
        File* Find(const char* name);

        sead::CriticalSection m_CS; // 0x00
        MainGroup m_Main;           // 0x1C
        SceneGroup m_Scene;         // 0x30
    };

    u32 m_SingletonDisposerBuffer[4]; // 0x00 the SingletonDisposer_
    u8 m_IsLoaded;                    // 0x10
    Table m_Table;                    // 0x14

    static StrMgr* s_pInstance;
};
ASSERT_SIZE(StrMgr, 0x5C);
} // namespace script
