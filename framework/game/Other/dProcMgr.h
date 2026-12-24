#pragma once

#include "types.h"

namespace oml::framework {
class Process;
} // namespace oml::framework

enum ProcName
{
    PROC_NAME_BEGIN = 0,
    PROC_NAME_USED_COUNT = 0x27F,
    PROC_NAME_COUNT = 0x29D,
};
extern const ProcName PROC_BS_SKB;

enum ProcType
{
    PROC_TYPE_BASE = 0,
    PROC_TYPE_SCENE = 1,
    PROC_TYPE_ACTOR = 2,
};

class ProcMgr
{
public:
    // a process of the class without a parent
    static oml::framework::Process* Create(ProcName name, u32 arg, ProcType type);
};
