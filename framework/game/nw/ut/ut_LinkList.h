#pragma once

#include "types.h"
#include "nw/ut/internal/ut_LinkListImpl.h"

namespace nw::ut {
// An intrusive list of T: the LinkListNode of an object is TNodeOffset bytes into it.
template <typename T, long TNodeOffset>
class LinkList : public internal::LinkListImpl
{
public:
    LinkList() {}
    static LinkListNode* GetNodeFromPointer(T* p)
    {
        return reinterpret_cast<LinkListNode*>(reinterpret_cast<uptr>(p) + TNodeOffset);
    }

    void PushBack(T* p) { insert(end(), GetNodeFromPointer(p)); }
    void Erase(T* p) { erase(GetNodeFromPointer(p)); }
};
} // namespace nw::ut
