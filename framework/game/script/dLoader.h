#pragma once

#include "types.h"
#include "Other/ddLoadSplit.h"
#include "ssys/ma/dFileData.h"

namespace script {
class Loader
{
public:
    // a load in pieces that may keep the buffer of someone else
    class LoadSplit : public ::dLoadSplit
    {
    public:
        // (inline; the base is value-initialized: cleared first)
        LoadSplit() : dLoadSplit(), m_IsBorrowed(0) {}
        virtual ~LoadSplit();
        // the buffer is forgotten when it is not ours
        virtual void OnReset();

        u8 m_IsBorrowed;  // 0xEB the buffer is not ours
    };

    // the file data with a flag
    struct Data : public ssys::ma::FileData
    {
        Data() : m_IsKept(false) {}

        bool m_IsKept;  // 0x0D the data stays: Load reports success at once
    };

    explicit Loader(bool isSplit);

    u8 m_IsSplit;        // 0x00 loaded in pieces (m_Split, else m_Data)
    u8 m_IsLoaded;       // 0x01
    Data m_Data;         // 0x04
    LoadSplit m_Split;   // 0x14
};
ASSERT_SIZE(Loader, 0x100);
} // namespace script
