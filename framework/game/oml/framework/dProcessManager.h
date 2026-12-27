#pragma once

#include "types.h"
#include "oml/framework/dProcess.h"

namespace oml::framework {
struct ProcessFactory
{
    Process* (*create)();           // 0x0
    void (*destroy)(Process* p);    // 0x4
};

struct ProcessInfo
{
    ProcessIndex index;     // 0x0
    const char* name;       // 0x4
    u16 calcPriority;       // 0x8
    u16 drawPriority;       // 0xA
};

// The processes of the game: a tree of all processes (parents and children), the lists of the steps, a slot per
// handle (1024) and flags that pause or hide the children of a process.
class ProcessManager
{
public:
    ProcessManager() = delete; // (the class is larger, only what is used is here)
    static ProcessManager* Get();
    // the tables of the process classes
    static void SetTables(const ProcessInfo* infos, const ProcessFactory* factories, s32 count);

    // a process of the class without a parent / as a child (NULL for a stopped or stopping parent)
    Process* CreateProcess(ProcessIndex index, u32 arg, u8 type);
    Process* CreateProcess(ProcessIndex index, Process* parent, u32 arg, u8 type);
    // the first process of the class after parent (NULL: from the top)
    Process* FindProcess(ProcessIndex index, const Process* parent) const;

    static const ProcessInfo* s_pInfos;
    static const ProcessFactory* s_pFactories;
};
ASSERT_SIZE(ProcessFactory, 0x8);
ASSERT_SIZE(ProcessInfo, 0xC);
} // namespace oml::framework
