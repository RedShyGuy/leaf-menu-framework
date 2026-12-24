#pragma once

#include "types.h"

namespace ssys::st {
// a node of a doubly linked list (ssys::st::List)
class ListNode
{
public:
    ListNode() : m_pPrev(NULL), m_pNext(NULL) {}
    virtual ~ListNode();

    ListNode* m_pPrev;  // 0x4
    ListNode* m_pNext;  // 0x8
};
ASSERT_SIZE(ListNode, 0xC);
} // namespace ssys::st
