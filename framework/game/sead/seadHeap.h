#pragma once

#include "types.h"
#include "sead/RuntimeTypeInfo/seadRoot.h"
#include "sead/hostio/seadReflexible.h"
#include "sead/seadCriticalSection.h"
#include "sead/seadIDisposer.h"
#include "sead/seadINamable.h"

namespace sead {
class Stream;
template <typename T> class BufferedSafeStringBase;
template <typename T> class SafeStringBase;
} // namespace sead

namespace sead::RuntimeTypeInfo {
class Interface;
} // namespace sead::RuntimeTypeInfo

namespace sead {
// A heap: a block of memory of the parent heap (or of the arena for the root heaps) with child heaps and the objects
// that are destroyed with it (disposers).
class Heap : public ::sead::IDisposer, public ::sead::INamable, public ::sead::hostio::Reflexible
{
public:
    // where the heap is in its memory (1: at the start, the blocks after it; -1: at the end)
    enum HeapDirection
    {
        HEAP_DIRECTION_FORWARD = 1,
        HEAP_DIRECTION_REVERSE = -1,
    };

    // (called by the constructors of the derived heaps, never inline)
    Heap(const SafeStringBase<char>& name, Heap* parent, void* start, u32 size, HeapDirection direction,
                         bool enableLock);
    virtual ~Heap();
    // whether the class is the one of typeInfo or derives from it
    virtual bool isKindOf(const RuntimeTypeInfo::Interface* typeInfo) const
    {
        return typeInfo == getTypeInfoStatic();
    }
    virtual const RuntimeTypeInfo::Interface* getTypeInfo() const
    {
        return getTypeInfoStatic();
    }
    // the type information of the class
    static const RuntimeTypeInfo::Interface* getTypeInfoStatic()
    {
        static const RuntimeTypeInfo::Root s_TypeInfo;
        return &s_TypeInfo;
    }
    // destroys the heap and gives its memory back to the parent
    virtual void destroy() = 0;
    // shrinks the heap to what is allocated; the new size
    virtual u32 adjust() = 0;
    virtual void* tryAlloc(u32 size, s32 alignment) = 0;
    virtual void free(void* ptr) = 0;
    // changes the size of the block ptr at its start or at its end; the memory of the block, NULL if
    // it failed
    virtual void* resizeFront(void* ptr, u32 newSize) = 0;
    virtual void* resizeBack(void* ptr, u32 newSize) = 0;
    // only ExpHeap does it
    virtual void* tryRealloc(void* ptr, u32 newSize, s32 alignment);
    virtual void freeAll() = 0;
    // the memory of the heap
    virtual const void* getStartAddress() const = 0;
    virtual const void* getEndAddress() const = 0;
    virtual u32 getSize() const = 0;
    virtual u32 getFreeSize() const = 0;
    virtual u32 getMaxAllocatableSize(s32 alignment) const = 0;
    virtual bool isInclude(const void* ptr) const = 0;
    // what the heap can do
    virtual bool isFreeable() const = 0;
    virtual bool isResizable() const = 0;
    virtual bool isAdjustable() const = 0;
    // empty in the release build
    virtual void dump() const;
    // writes the properties of the heap as YAML lines (indented by indent spaces) to the stream
    virtual void dumpYAML(Stream* stream, s32 indent) const;
    // (empty; name unknown)
    virtual void vf_0x5C();
    // the name "$SEAD_META_HEAP_%03d" with the used part in 10 percent steps
    virtual s32 formatMetaName(BufferedSafeStringBase<char>* name) const;

    void* mStart;                     // 0x1C
    u32 mSize;                        // 0x20
    Heap* mParent;                    // 0x24
    alignas(4) u8 mChildren[0x10];       // 0x28, OffsetList<Heap>
    alignas(4) u8 mListNode[0x8];               // 0x38, in the children of the parent, ListNode
    alignas(4) u8 mDisposerList[0x10]; // 0x40, OffsetList<IDisposer>
    HeapDirection mDirection;         // 0x50
    CriticalSection mCS;              // 0x54
    u16 mFlag;                        // 0x70
    u16 mHeapId;                      // 0x72, from a counter of all heaps
};
ASSERT_SIZE(Heap, 0x74);
} // namespace sead
