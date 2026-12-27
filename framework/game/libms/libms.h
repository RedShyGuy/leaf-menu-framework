#pragma once

#include "types.h"

namespace libms {
// a message binary ("MsgStdBn")
class Message
{
public:
    Message() : m_pBinary(NULL), m_pData(NULL) {}
    void Initialize(const void* data);
    void Finalize();
    // NULL: there is no such label
    const void* GetTextByLabel(const char* label);

private:
    void* m_pBinary;     // 0x0
    const void* m_pData; // 0x4
};
ASSERT_SIZE(Message, 0x8);
} // namespace libms
