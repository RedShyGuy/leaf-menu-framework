#pragma once

#include "types.h"

namespace ssys::st {
class ListNode;

// a doubly linked list of ListNodes
class List
{
public:
    List() : m_pFirst(NULL), m_pLast(NULL) {}
    virtual ~List();

    ListNode* m_pFirst;  // 0x4
    ListNode* m_pLast;  // 0x8
};
ASSERT_SIZE(List, 0xC);
} // namespace ssys::st
