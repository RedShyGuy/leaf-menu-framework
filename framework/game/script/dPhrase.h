#pragma once

#include "types.h"

namespace script {
class Insert;

// The phrase of a message: the game sets the inserted words through it (the functions pass the values to the
// insert). Function names after the slots of Insert (ours).
class Phrase
{
public:
    explicit Phrase(Insert* pInsert) : m_pInsert(pInsert) {}
    virtual ~Phrase() {}
    // (inline copy)
    Insert* GetInsert() { return m_pInsert; }

    Insert* m_pInsert; // 0x4
};
} // namespace script
