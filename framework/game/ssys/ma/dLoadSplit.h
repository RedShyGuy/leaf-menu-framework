#pragma once

#include "types.h"
#include "sead/seadFixedSafeString.h"
#include "ssys/ma/dFile.h"
#include "ssys/st/dListNode.h"

namespace sead {
class Heap;
template <typename T> class SafeStringBase;
} // namespace sead

namespace ssys::ma {
// loads a file into a buffer of a heap in pieces, at once or (async) on the thread of LoadSplitMgr; the node links it
// into the queue of LoadSplitMgr.
class LoadSplit : public ::ssys::st::ListNode
{
public:
    enum State
    {
        STATE_NONE = 0,
        STATE_REQUESTED = 1,   // waits in the queue
        STATE_LOADING = 2,
        STATE_DONE = 3,
        STATE_ERROR = 4,
        STATE_CANCELED = 5,
        STATE_CANCELING = 6,   // the thread resets it
    };

    LoadSplit()
        : m_pHeap(NULL), m_pData(NULL), m_Size(0), _D8(0), m_ChunkSize(0), m_ReadSize(0), m_Alignment(0),
          m_State(STATE_NONE), m_IsAsync(false), m_IsCancelRequested(false)
    {
    }
    virtual ~LoadSplit();
    // when the file is in the buffer
    virtual void OnLoaded();
    // when the load is reset
    virtual void OnReset();
    // async
    bool Read(const sead::SafeStringBase<char>& path, sead::Heap* heap, u32 alignment, u32 chunkSize);
    bool IsSucceeded() const;

    File m_File;                        // 0x0C
    sead::FixedSafeString<128> m_Path;  // 0x40
    sead::Heap* m_pHeap;                // 0xCC
    u8* m_pData;                      // 0xD0
    u32 m_Size;                         // 0xD4
    u32 _D8;                            // 0xD8
    u32 m_ChunkSize;                    // 0xDC
    u32 m_ReadSize;                     // 0xE0
    u32 m_Alignment;                    // 0xE4
    u8 m_State;                         // 0xE8 State
    bool m_IsAsync;                     // 0xE9
    bool m_IsCancelRequested;           // 0xEA
};
ASSERT_SIZE(LoadSplit, 0xEC);
} // namespace ssys::ma
