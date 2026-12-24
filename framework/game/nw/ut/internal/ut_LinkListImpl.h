#pragma once

#include "types.h"

namespace nw::ut {
// The links of an object in an intrusive doubly linked list (LinkList).
class LinkListNode
{
public:
    LinkListNode() : m_pNext(NULL), m_pPrev(NULL) {}

    LinkListNode* m_pNext; // 0x0
    LinkListNode* m_pPrev; // 0x4
};
ASSERT_SIZE(LinkListNode, 0x8);
} // namespace nw::ut

namespace nw::ut::internal {
// The untyped part of LinkList: a ring of nodes around m_Node, which is the end of the list.
class LinkListImpl
{
public:
    // a position in the list (the node it points to)
    class iterator
    {
    public:
        explicit iterator(LinkListNode* pNode) : m_pNode(pNode) {}

        LinkListNode* m_pNode;
    };
    LinkListImpl() : m_Count(0)
    {
        m_Node.m_pNext = &m_Node;
        m_Node.m_pPrev = &m_Node;
    }
    iterator end() { return iterator(&m_Node); }

    // the node goes in front of the position
    iterator insert(iterator it, LinkListNode* pNode);
    // the node is taken out of the list; the position behind it
    iterator erase(LinkListNode* pNode);
    // the node as a position and erases up to the next one
    iterator erase(iterator it);
    // the nodes from first up to last are taken out of the list; last
    iterator erase(iterator first, iterator last);

    s32 m_Count;         // 0x0
    LinkListNode m_Node; // 0x4 (the end of the list)
};
ASSERT_SIZE(LinkListImpl, 0xC);
} // namespace nw::ut::internal
