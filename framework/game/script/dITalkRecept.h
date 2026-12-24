#pragma once

#include "types.h"
#include "script/dIRecept.h"
#include "script/dWordFix.h"
#include "sead/seadFixedSafeString.h"

namespace script {
class IWord;
class TalkSystem;
struct ChoiceItem;
struct Tag;
struct TalkLabel;
} // namespace script

namespace sead {
template <typename T, s32 N> class CheckedArray;
} // namespace sead

namespace script {
// The recept of the conversations: the object the game gives a talk (an NPC, an object, a menu) that answers the tags
// of TalkSeq (branches, events) on top of the words of IRecept, with the name of the speaker for the sex tags. The
// slots after IRecept have default bodies here; their, after the tags of TalkSeq that call them (the
// others after their slot).
class ITalkRecept : public ::script::IRecept
{
public:
    ITalkRecept();
    virtual ~ITalkRecept();

    // the sex of the speaker after the gender of its name (4: unknown)
    virtual s32 GetSex();
    // the sex of the speaker for the sex tags (1: male, 2: female); by default the gender of the name Func56DE5C
    // gives for 4 (4: unknown)
    virtual s32 GetSpeakerSex();
    virtual void Slot94();
    // a new message starts (the message is copied from the jump)
    virtual void OnMessage(TalkLabel* message);
    // the file of the message is loaded
    virtual void OnMessageStart(TalkLabel* message);
    // the text starts (byte 3 of the attribute of the message, < 18)
    virtual void OnBegin(u8 value);
    // a page is done (byte 4 of the attribute of the message, < 18)
    virtual void OnPageEnd(u8 value);
    // a choice was made
    virtual void OnChoice(const ChoiceItem* item, s32 cursor);
    // the message ends
    virtual void OnEnd();
    virtual bool ProcessTag2(const Tag* tag);
    // the tag 3 (index < 47): false holds the text at the tag until the recept is ready
    virtual bool ProcessTag3(const Tag* tag);
    // the word of the insert slot 0x198 (TalkInsert::UpdateWord198)
    virtual void GetWord198(IWord* word);
    virtual void OnTag7(u32 index);
    virtual void OnTag7_18(u8 a, u8 b, u16 c, u16 d);
    // the label of the branch tag 10/0 (the tag holds an index and two labels)
    virtual s32 GetBranch10_0(const Tag* tag);
    // the label of the branch tag 10/11 (negative: none)
    virtual s32 GetBranch10_11(const Tag* tag);
    // the label of the branch tag 10/23 (the tag holds an index and two labels)
    virtual s32 GetBranch10_23(const Tag* tag);
    // the label of the branch tag 10/28 (negative: none)
    virtual s32 GetBranch10_28();
    virtual s32 GetBranch10_30(const Tag* tag);
    // the tags 11 (index < 6) and 12 (index < 10)
    virtual void OnTag11(const Tag* tag);
    virtual void OnTag12(const Tag* tag);
    virtual void OnTag16(const Tag* tag);
    virtual void OnTag13_0(const Tag* tag);
    virtual bool ProcessTag13_3(const Tag* tag);
    virtual void OnTag13_4(const Tag* tag);
    virtual void OnTag13_5(const Tag* tag);
    // the mood of the speech sounds (< 6)
    virtual s32 GetMood();
    // the voices of the speech sounds
    virtual void GetVoices(sead::CheckedArray<u8, 4>* voices);

    // the next message (the talk takes it when a message ends without a jump; see TalkLabel)
    TalkSystem* m_pOwner;                  // 0x04 (set by TalkSystem::SetRecept)
    sead::FixedSafeString<32> m_File;      // 0x08 the file of the next message
    sead::FixedSafeString<8> m_Label;      // 0x34 its label (empty: none)
    s32 m_Number;                          // 0x48 its label as a number (-1: none)
    WordFix<9> m_Name;                     // 0x4C the name of the speaker
    u8 m_NameMode;                         // 0x78 (3)
};
ASSERT_SIZE(ITalkRecept, 0x7C);
} // namespace script
