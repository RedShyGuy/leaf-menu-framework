#pragma once

#include "types.h"
#include "state/dMode.h"

class Caution : public ::state::Mode<Caution>
{
public:
    Caution(); // ctor address unknown
    virtual void vf_0x00();
    virtual void vf_0x04();

    // the LayoutMgr while it is shown
    void Initialize();
};
