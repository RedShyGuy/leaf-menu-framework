#pragma once

#include "types.h"
#include "script/dIWord.h"

namespace script {
class WordPtr : public ::script::IWord
{
public:
    WordPtr() : m_pBuffer(NULL), m_Size(0) {}
    WordPtr(char16* buffer, u32 size);
    virtual ~WordPtr();
    virtual char16* GetWord();
    virtual const char16* GetWord() const;
    virtual u32 GetSize() const;
    // copies a text (without tags into a word of the save data; a save text with tags clears the word)
    virtual void Copy(const IWord& src);
    virtual void Append(const IWord& src);
    virtual void Clear();
    virtual void Fill(char16 c, u32 num);

    char16* m_pBuffer;  // 0x4
    u32 m_Size;         // 0x8
};

// the empty character of the words
extern const char16 WORD_NULL_CHAR;
ASSERT_SIZE(WordPtr, 0xC);
} // namespace script
