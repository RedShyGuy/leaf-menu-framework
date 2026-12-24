#pragma once

#include "types.h"
#include "nw/ut/internal/ut_LinkListImpl.h"

namespace nw::lyt::internal {
// The link of a pane in the child list of its parent. Constructor and destructor are inline.
class PaneBase
{
public:
    PaneBase() {}
    virtual ~PaneBase() {}

    ut::LinkListNode m_Link; // 0x4
};
ASSERT_SIZE(PaneBase, 0xC);
} // namespace nw::lyt::internal
