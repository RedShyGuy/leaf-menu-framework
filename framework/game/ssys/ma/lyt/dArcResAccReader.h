#pragma once

#include "types.h"
#include "ssys/ma/dLoadSplit.h"
#include "ssys/ma/lyt/dArcResAcc.h"

namespace ssys::ma::lyt {
class ArcResAccReader : public ::ssys::ma::lyt::ArcResAcc
{
public:
    ArcResAccReader() : m_pArc(NULL) {}
    virtual ~ArcResAccReader();
    void Clear();
    bool SetArc(const void* data)
    {
        m_pArc = data;
        return SetData(data, ".");
    }
    const void* GetArc() const { return m_pArc; }
    static u32 s_DefaultAlignment;
    static u32 s_DefaultChunkSize;

    const void* m_pArc;       // 0x158
    LoadSplit m_LoadSplit;    // 0x15C
};
ASSERT_SIZE(ArcResAccReader, 0x248);
} // namespace ssys::ma::lyt
