#pragma once

#include "types.h"
#include "state/dBase.h"

namespace state {
// A state machine: the state is a member function of T that is called every frame, with a transition before it.
template <typename T>
class Mode : public ::state::Base<T>
{
public:
    typedef typename ::state::Base<T>::Func Func;

    // a named state (debug)
    struct Info
    {
        const char* names;
        Func transition;
        Func state;
    };

    Mode() : m_Callback(NULL), m_CallbackCounter(0), m_Calling(false), m_pInfos(NULL), m_Count(0) {}
    virtual ~Mode() {}
    // the name of a state (debug; see FindName)
    virtual const char* GetName(Func func) const { return FindName(func); }

    // the name of a state from the table (the last match; none when disabled)
    const char* FindName(Func func) const
    {
        const char* name = NULL;
        if (this->m_Enabled) {
            for (u32 i = 0; i < m_Count; i++) {
                if (m_pInfos[i].state == func) {
                    name = m_pInfos[i].names;
                }
            }
        }
        return name;
    }

    // the state becomes func if the table has it (its transition is called once)
    void Change(Func func) { ChangeInline(func); }
    inline void ChangeInline(Func func)
    {
        Func state = NULL;
        Func transition = NULL;
        for (u32 i = 0; i < m_Count; i++) {
            if (m_pInfos[i].state == func) {
                if (m_pInfos[i].transition != NULL) {
                    transition = m_pInfos[i].transition;
                }
                state = func;
            }
        }
        if (state == NULL) {
            return;
        }
        m_Callback = state;
        if (transition != NULL) {
            m_Calling = true;
            (static_cast<T*>(this)->*transition)();
            m_Calling = false;
        }
    }
    // (inline) the table of the states; the machine starts in the first one after its transition
    void Start(const char* name, const Info* infos, u32 count)
    {
        this->m_pName = name;
        this->m_Enabled = false;
        m_pInfos = infos;
        m_Count = count;
        m_Calling = false;
        if (infos[0].transition != NULL) {
            (static_cast<T*>(this)->*infos[0].transition)();
        }
        m_Callback = infos[0].state;
    }
    // calls the current state; counts the frames it stays the same
    void Call()
    {
        const Func func = m_Callback;
        if (func != NULL) {
            (static_cast<T*>(this)->*func)();
        }
        if (func == m_Callback) {
            m_CallbackCounter++;
        } else {
            m_CallbackCounter = 0;
        }
    }
    Func GetState() const { return m_Callback; }

    Func m_Callback;          // 0x0C
    u32 m_CallbackCounter;    // 0x14
    bool m_Calling;           // 0x18
    const Info* m_pInfos;     // 0x1C
    u32 m_Count;              // 0x20
};
} // namespace state
