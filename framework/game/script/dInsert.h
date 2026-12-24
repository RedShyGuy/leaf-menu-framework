#pragma once

#include "types.h"

namespace script {
// The words that the tags of the messages insert: per kind of word an array (mostly 10, for the parameter of the tag)
// with slots to empty, set, update (from the recept of the message, with the inflection) and get them. The derived
// classes (TalkInsert, MailInsert, UiInsert) add their own words and the recept.
class Insert
{
public:
    Insert() = delete; // (the class is larger, only what is used is here)
    virtual ~Insert(); // the deleting destructor is in the derived classes

    // all words are emptied
    virtual void Clear();
};
} // namespace script
