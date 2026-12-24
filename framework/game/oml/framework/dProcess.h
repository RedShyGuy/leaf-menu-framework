#pragma once

#include "types.h"

namespace oml::framework {
enum Result
{
    RESULT_INVALID = 0, // the step could not run (Can... returned false)
    RESULT_FAIL = 1,    // the process is stopped
    RESULT_SUCCESS = 2,
    RESULT_RETRY = 3,   // the step runs again next time
};

typedef u16 ProcessIndex;

// A process of the framework of the game: made by the ProcessManager from a class index, it runs through the steps
// Initialize, then Calc and Draw every frame, and Finalize after it was stopped.
class Process
{
public:
    Process();
    virtual ~Process();
    virtual bool CanInitialize() const;
    virtual Result Initialize() { return RESULT_SUCCESS; }
    virtual void HandleInitializationResult(Result result);
    virtual bool CanFinalize() const;
    virtual Result Finalize() { return RESULT_SUCCESS; }
    virtual void HandleFinalizationResult(Result result);
    virtual bool CanCalc() const;
    virtual Result Calc();
    virtual void HandleCalcResult(Result result);
    virtual bool CanDraw() const;
    virtual Result Draw();
    virtual void ProcessDrawResult(Result result);
    virtual void OnNotify();
    void StopSelf();
    template <typename T>
    static Process* Create();
    // destroys a process (deleting destructor)
    static void Destroy(Process* process);
    // memory of the nothrow operator new[], cleared (NULL when there is none: new tests the result)
    static void* operator new(size_t size) throw();
    static void operator delete(void* p);

    s32 m_Handle;                       // 0x04 the slot in the low 10 bits
    u32 m_Arg;                          // 0x08 given to CreateProcess
    ProcessIndex m_Index;               // 0x0C the class
    u8 m_State;                         // 0x0E State
    bool m_IsStopped;                   // 0x0F stopped, not yet in the finalize list
    bool m_IsActivationPending;         // 0x10 initialized during the calc step: into the lists at the next update
    bool m_IsInitializationDeferred;    // 0x11 made during the initialization step: into the list at the next update
    u8 m_Type;                          // 0x12 given to CreateProcess
};

// the factory of a process class (the process table Other/dProcessTables.cpp instantiates them through their
// addresses; they call the constructors that are not defined in the headers out of line)
template <typename T>
Process* Process::Create()
{
    return new T();
}
ASSERT_SIZE(Process, 0x14);
} // namespace oml::framework
