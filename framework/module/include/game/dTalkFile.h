#pragma once

#include "types.h"
#include "libms/libms.h"

namespace sead {
class Heap;
} // namespace sead

namespace leaf {
namespace game {
// The messages of a talk file of the game (Script/Talk/<name>.umsbt). Such a file has all languages of the game version and can
// be larger than the memory that is free, so only the language of the console is read.
class TalkFile
{
public:
    TalkFile() : m_pHeap(NULL), m_pData(NULL) {}
    ~TalkFile();

    // false: it is missing or there is no memory
    bool Load(const char* name, sead::Heap* heap);
    // the text with its tags (NULL: there is no such label); it can be changed and is there as long as this object
    char16* FindText(const char* label);

private:
    sead::Heap* m_pHeap;
    u8* m_pData;
    libms::Message m_Message;
};
} // namespace game
} // namespace leaf
