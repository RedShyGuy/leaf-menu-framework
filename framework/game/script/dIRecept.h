#pragma once

#include "types.h"

namespace script {
class IWord;
class WordNumDigit;
template <u32 N, typename T> class WordKey;

// The recept of a message: the game object that provides the values of the inserted words (Insert asks it when a word
// is empty). The default implementations do nothing; slot names after the words of Insert they fill.
class IRecept
{
public:
    IRecept() {}
    virtual ~IRecept() {}
    virtual void GetNumber(WordNumDigit* number, s32 digits, u32 index);
    virtual void GetYear(s32* value, u32 index);
    virtual void GetMonth(s32* month, u32 index);
    virtual void GetDay(s32* day, u32 index);
    virtual void GetTag4_18(IWord* word);
    virtual void GetTag4_19(s32* value, u32 index);
    virtual void GetTag4_20(s32* value, u32 index);
    virtual void GetTag5_2(IWord* word);
    virtual void GetTag5_3(IWord* word);
    virtual void GetWord228(WordKey<9, int>* words, u32 index);
    virtual void GetTag5_7(IWord* word);
    virtual void GetWord238(IWord* word);
    virtual void GetTag5_12(IWord* word);
    virtual void GetTag5_31(IWord* word, u32 index);
    virtual void GetWord298(WordKey<9, int>* words, u32 index);
    virtual void GetTag5_35(IWord* word, u32 index);
    virtual void GetTag5_32(IWord* word, u32 index);
    virtual void GetWord2AC(IWord* word, u32 index, u32 subIndex);
    virtual void GetWord2B4(IWord* word, u32 index);
    virtual void GetWord2B8(IWord* word, u32 index);
    virtual void GetWord2BC(IWord* word, u32 index);
    virtual void GetWord2C0(IWord* word, u32 index);
    virtual void GetTag17_4(IWord* word, u32 index);
    virtual void GetTag17_5(IWord* word);
    virtual void GetWord2CC(IWord* word, u32 index);
    virtual void GetTag0_4(u64* value);
    virtual void GetTag17_8(IWord* word);
    virtual void GetWord2D8(IWord* word, u32 index);
    virtual void GetTag20_0(IWord* word, u32 index);
    virtual void GetTag20_1(IWord* word, u32 index);
    virtual void GetTag20_2(IWord* word, u32 index);
    virtual void GetTag20_3(IWord* word);
    // the index of a STR_Common string for the gender of the word of attribute 8 (Japan only; none: -1)
    virtual s32 GetValue88(u8 gender);
    // the sex of the speaker for the words by sex (1: male, 2: female)
    virtual s32 GetSex() = 0; // slot 0x8C
    // the sex of the speaker for the sex tags (1: male, 2: female)
    virtual s32 GetSpeakerSex() = 0; // slot 0x90
};
} // namespace script
