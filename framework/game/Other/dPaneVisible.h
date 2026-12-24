#pragma once

#include "types.h"
#include "nw/lyt/lyt_Pane.h"

// shows or hides a pane
inline void SetFlagVisible(nw::lyt::Pane* pane, bool visible)
{
    pane->m_Flag = (pane->m_Flag & ~nw::lyt::Pane::FLAG_VISIBLE) | visible;
}
