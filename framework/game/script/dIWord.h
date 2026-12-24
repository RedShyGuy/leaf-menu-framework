#pragma once

#include "types.h"

namespace script {
struct WordInfo;

// a text that is inserted into messages; the derived classes hold it or point to it
class IWord
{
public:
    IWord() {}
    virtual ~IWord() {}
    // NULL for a constant text
    virtual char16* GetWord() = 0; // slot 0x08
    virtual const char16* GetWord() const = 0; // slot 0x0C
    virtual u32 GetSize() const = 0; // slot 0x10
    virtual void Copy(const IWord& src) = 0; // slot 0x14
    virtual void Append(const IWord& src) = 0; // slot 0x18
    // fills the whole buffer with 0
    virtual void Clear() = 0; // slot 0x1C
    // fills num characters (0: all but the last) with c and terminates the text
    virtual void Fill(char16 c, u32 num) = 0; // slot 0x20
    virtual WordInfo* GetInfo();
    virtual const WordInfo* GetInfo() const;
    // the words of the save data (WordPtrSv, WordCPtrSv)
    virtual bool IsSv() const;

    // the number of characters before the end of the text
    u32 GetLength() const
    {
        u32 size = GetSize();
        const char16* text = GetWord();
        s32 count = (text + size - 1) - text + 1;
        u32 length = 0;
        for (s32 i = 1; i < count && *text != 0; i++, text++) {
            length++;
        }
        return length;
    }
};
ASSERT_SIZE(IWord, 0x4);
} // namespace script
