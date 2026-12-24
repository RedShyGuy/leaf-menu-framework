#pragma once

#include "types.h"
#include "script/dIWord.h"

namespace script {
// a word on a constant text: GetWord gives NULL and the writing slots do nothing
class WordCPtr : public ::script::IWord
{
public:
    WordCPtr() : m_pWord(NULL), m_Size(0) {}
    WordCPtr(const char16* word, u32 size) : m_pWord(word), m_Size(size) {}
    virtual ~WordCPtr();
    virtual char16* GetWord();
    virtual const char16* GetWord() const;
    virtual u32 GetSize() const;
    virtual void Copy(const IWord& src);
    virtual void Append(const IWord& src);
    virtual void Clear();
    virtual void Fill(char16 c, u32 num);

    const char16* m_pWord;  // 0x4
    u32 m_Size;             // 0x8
};
ASSERT_SIZE(WordCPtr, 0xC);
} // namespace script
