#pragma once

#include "types.h"

namespace nn::ro::detail {
struct ExceptionIndexEntry;
struct ExitFunction;

// (permanent, invalid argument, 4): the module has no control object
const bit32 RESULT_NO_CONTROL_OBJECT = 0xD8E12C04;

// the commands of the control object of a module
enum ControlCommand
{
    CONTROL_GET_EXCEPTION_INDEX = 0,    // out: ExceptionIndexNode*
    CONTROL_SET_FUNCTION_LIST = 1,      // out: the FunctionList storage
    CONTROL_GET_FUNCTION_LIST = 2,      // out: FunctionList*
    CONTROL_GET_CONSTRUCTORS = 3,       // out: FunctionRange
    CONTROL_GET_CONSTRUCTORS_2 = 4      // out: FunctionRange
};

// The code of a module and its exception index table, in a list for the unwinder; the first node is the one of the
// program
struct ExceptionIndexNode
{
    ExceptionIndexNode* m_Previous;     // 0x00
    ExceptionIndexNode* m_Next;         // 0x04
    uptr m_CodeBegin;                   // 0x08
    uptr m_CodeEnd;                     // 0x0C
    const ExceptionIndexEntry* m_TableBegin;    // 0x10
    const ExceptionIndexEntry* m_TableEnd;      // 0x14
};

struct FunctionList
{
    ExitFunction* m_Functions;  // 0x0
    s32 m_Count;                // 0x4
};

struct FunctionRange
{
    void (**m_Begin)();
    void (**m_End)();
};
ASSERT_SIZE(ExceptionIndexNode, 0x18);
} // namespace nn::ro::detail
