#pragma once

#include "types.h"
#include "sead/seadFileDeviceMgr.h"
#include "sead/seadHeap.h"
#include "sead/seadHeapMgr.h"

namespace ssys::ma {
class FileData
{
public:
    FileData() : m_pHeap(NULL), m_pData(NULL), m_Size(0), m_IsLoaded(false) {}
    ~FileData() {}

    // false if it fails or another file is loaded
    bool Load(const char* path, sead::Heap* heap, s32 alignment);
    // frees the buffer
    void Unload()
    {
        if (m_IsLoaded) {
            if (m_pHeap != NULL) {
                sead::ScopedCurrentHeapSetter setter(m_pHeap);
                sead::FileDeviceMgr::s_pInstance->unload(m_pData);
            }
        } else if (m_pHeap != NULL && m_Size != 0) {
            m_pHeap->free(m_pData);
        }
        m_pHeap = NULL;
        m_pData = NULL;
        m_Size = 0;
        m_IsLoaded = false;
    }

    sead::Heap* m_pHeap;  // 0x0
    u8* m_pData;          // 0x4
    u32 m_Size;           // 0x8
    bool m_IsLoaded;      // 0xC the buffer is from tryLoad (else it is freed with the heap)
};
ASSERT_SIZE(FileData, 0x10);
} // namespace ssys::ma
