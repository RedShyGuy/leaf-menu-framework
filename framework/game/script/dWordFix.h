#pragma once

#include "types.h"
#include "script/dIWord.h"
#include "script/dWordPtr.h"

namespace script {
struct WordInfo
{
    WordInfo();
    ~WordInfo() {}

    WordInfo& operator=(const WordInfo& info);
    void Reset();

    // the inflection of the word from its tag 14/0 (InflectEngine); the grammar tags of SeqEngine use it
    u8 color;   // 0x0 the grammatical gender (GENDER tags: 1, 2, 3 select the 1st, 2nd, 3rd form; 4 by default = unknown)
    s32 begin;  // 0x4 the article of the ARTICLE tags of kind 1 (index of STR_Article; -1 by default)
    s32 buf;    // 0x8 the article of kind 2 (-1 by default)
};

template <u32 N>
class WordFix : public WordPtr
{
public:
    WordFix() : WordPtr(m_Buffer, N)
    {
        std::memset(m_Buffer, 0, sizeof(m_Buffer));
        for (u32 i = 0; i < N; i++) {
            m_Buffer[i] = WORD_NULL_CHAR;
        }
    }
    virtual ~WordFix() {}
    virtual void Copy(const IWord& src)
    {
        WordPtr::Copy(src);
        const WordInfo* info = src.GetInfo();
        if (info != NULL) {
            m_Info = *info;
        } else {
            m_Info.Reset();
        }
    }
    virtual void Clear()
    {
        WordPtr::Clear();
        m_Info.Reset();
    }
    virtual WordInfo* GetInfo() { return &m_Info; }
    virtual const WordInfo* GetInfo() const { return &m_Info; }

    WordInfo m_Info;        // 0x0C
    char16 m_Buffer[N];     // 0x18
};
template <>
WordFix<20u>::WordFix();
template <>
WordFix<21u>::WordFix();
ASSERT_SIZE(WordInfo, 0xC);
} // namespace script
