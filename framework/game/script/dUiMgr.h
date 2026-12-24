#pragma once

#include "types.h"
#include "nn/fnd/fnd_DateTime.h"
#include "script/dIUiRecept.h"
#include "script/dInsert.h"
#include "script/dPhrase.h"
#include "script/dUiPhrase.h"
#include "script/dUiSystem.h"
#include "script/dWordPtr.h"
#include "time/time_Api.h"

namespace script {
class IWord;
class UiInsert;
class UiPhrase;
class UiSeq;

// The texts of the user interface with inserted words: a singleton whose SingletonDisposer_ lies in its first 16
// bytes.
class UiMgr
{
public:
    UiMgr() = delete; // (the class is larger, only what is used is here)
    // the recept of the next texts (NULL: none)
    void Begin(IUiRecept* recept)
    {
        m_pRecept = recept;
        m_System.m_pRecept = recept;
        if (recept != NULL) {
            recept->m_pOwner = &m_System;
        }
        m_System.m_Unknown0x10 = 1;
        *m_System.m_pDate = *time::GetCurrentDate();
        Insert* insert = m_System.m_pPhrase->GetInsert();
        if (insert != NULL) {
            insert->Clear();
        }
        m_System.m_Text.Clear();
    }
    void End()
    {
        IUiRecept* recept = m_System.m_pRecept;
        if (recept != NULL) {
            recept->m_pOwner = NULL;
            m_System.m_pRecept = NULL;
        }
        m_pRecept = NULL;
    }
    // the string of the list and label with the inserted words into word; true: found
    bool ReadWordByLabel(IWord* word, const char* name, const char* label, u32 isColored);

    static UiMgr* s_pInstance;

    u32 m_SingletonDisposerBuffer[4];  // 0x000 the SingletonDisposer_
    UiSystem m_System;                 // 0x010
    IUiRecept* m_pRecept;              // 0xB34
};

// (inline; defined here, where the parts are complete)
inline UiSystem::~UiSystem()
{
    delete m_pDate;
    delete m_pSeq;
    delete m_pPhrase;
    delete m_pInsert;
}
} // namespace script
