#pragma once

#include "types.h"
#include "ssys/ma/lyt/dLayout.h"

class Layout : public ::ssys::ma::lyt::Layout
{
public:
    virtual ~Layout();
    void DrawSave(); // falls into ssys::ma::lyt::Layout::DrawSave
    void UpdateProj();
    Layout();
};
