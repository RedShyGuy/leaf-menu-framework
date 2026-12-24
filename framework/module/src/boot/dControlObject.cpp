// The control object of the module: nn::ro asks it for the static data of the module (see nn/ro/detail/detail_Api.h).

#include "nn/ro/detail/detail_Api.h"

using namespace nn::ro::detail;

// made by the linker script
extern "C" void (*__init_array_start[])();
extern "C" void (*__init_array_end[])();

namespace {
// (exceptions are not used: the exception index table is empty)
ExceptionIndexNode s_ExceptionIndex;
// (global objects with destructors are not used: the list stays empty)
FunctionList s_ExitFunctions;
} // namespace

extern "C" bit32 nnroControlObject_(void* out, u32 command)
{
    switch (command) {
    case CONTROL_GET_EXCEPTION_INDEX:
        *static_cast<ExceptionIndexNode**>(out) = &s_ExceptionIndex;
        return 0;
    case CONTROL_SET_FUNCTION_LIST:
        return 0;
    case CONTROL_GET_FUNCTION_LIST:
        *static_cast<FunctionList**>(out) = &s_ExitFunctions;
        return 0;
    case CONTROL_GET_CONSTRUCTORS:
        static_cast<FunctionRange*>(out)->m_Begin = __init_array_start;
        static_cast<FunctionRange*>(out)->m_End = __init_array_end;
        return 0;
    case CONTROL_GET_CONSTRUCTORS_2:
        static_cast<FunctionRange*>(out)->m_Begin = NULL;
        static_cast<FunctionRange*>(out)->m_End = NULL;
        return 0;
    }
    return RESULT_NO_CONTROL_OBJECT;
}
