#pragma once

namespace leaf {
// The pictures the game has for the title of its keyboard (Entry::Keyboard). They are textures of the game, nothing has to
// be added for them. (The numbers are those of characterIcon_nnn in Layout/common/cmn_title_win.arc.)
enum Icon
{
    ICON_SPEECH = 0,       // a speech bubble with letters
    ICON_SPEECH_ASK = 1,   // a speech bubble with a question mark
    ICON_FLAG = 2,         // the town flag
    ICON_SUITCASE = 3,
    ICON_NEEDLE = 4,       // needle and thread
    ICON_PENCIL_RED = 5,
    ICON_PENCIL_GREEN = 6,
    ICON_MUSIC = 21,       // a note
    ICON_BELLS = 23,       // a bag of Bells
    ICON_PRESENT = 20,
    ICON_LETTER = 24,
    ICON_BOX = 25,
    ICON_QUESTION_YELLOW = 30,
    ICON_QUESTION_RED = 38,
    ICON_KEY = 32,         // a person with a key
    ICON_CAKE = 34,
    ICON_GIFT_BAG = 35,
    ICON_CLOCK = 36,

    // the villagers with a job
    ICON_SABLE = 7,
    ICON_NOOKLING = 8,     // Timmy or Tommy
    ICON_MABEL = 9,
    ICON_SHRUNK = 10,
    ICON_REESE = 11,
    ICON_CYRUS = 12,
    ICON_KK_SLIDER = 13,
    ICON_FRANKLIN = 14,
    ICON_WENDELL = 15,
    ICON_JOAN = 16,
    ICON_LUNA = 17,
    ICON_ISABELLE = 18,
    ICON_LEILA = 19,
    ICON_REDD = 22,
    ICON_JACK = 26,
    ICON_BLATHERS = 27,
    ICON_CHIP = 28,
    ICON_NAT = 31,
    ICON_LLOID = 33,
    ICON_SNOWMAM = 37,
};
} // namespace leaf
