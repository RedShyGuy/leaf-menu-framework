#pragma once

#include "types.h"
#include "nw/lyt/lyt_ArcResourceAccessor.h"
#include "ssys/ma/lyt/dArcResourceAccessorVRAM.h"
#include "ssys/ma/lyt/dResAccInterface.h"

namespace ssys::ma::lyt {
class ArcResAcc : public ::ssys::ma::lyt::ResAccInterface
{
public:
    ArcResAcc();
    virtual ~ArcResAcc();

    // false if an archive is set already or it is not valid
    bool SetData(const void* arcData, const char* rootName)
    {
        if (m_pData != NULL) {
            return false;
        }
        m_pData = arcData;
        return m_ArcResourceAccessor.Attach(const_cast<void*>(arcData), rootName);
    }
    ArcResourceAccessorVRAM* GetResourceAccessorVRAM() { return &m_ArcResourceAccessor; }

    ArcResourceAccessorVRAM m_ArcResourceAccessor; // 0x0C
};
ASSERT_SIZE(ArcResAcc, 0x158);
} // namespace ssys::ma::lyt
