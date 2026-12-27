#pragma once

// A function of the project that is called instead of one of the game. The last resort: first look for a value, a table or a
// callback of the game that can be changed. The calls that go to it are listed in config/<title>/hooks.json, for every
// version of the game:
//
//     {
//         "hooks": [
//             {"name": "DayChange", "calls": [{"address": "0x00611F40", "original": "0xFAEC0B74"}]}
//         ],
//         "changes": []
//     }
//
// Only ARM code can be hooked, by its bl, b and blx. The calls go to the original function until the project sets its own:
//
//     LEAF_HOOK(DayChange, void (*)(bool)); // (the type of a pointer to the function)
//
//     void OnDayChange(bool isWhilePlaying) { UpdateDayChange(isWhilePlaying); ... } // (this calls the original)
//     void Initialize() { *LeafHook_DayChange = OnDayChange; }                       // (Plugin::OnStart)
//
// A function of a class gets its object as the first argument.
//
// "changes" are single words of code.bin that always have another value: {"address", "original", "value"}.
#define LEAF_HOOK(name, type) extern "C" __typeof__(type)* const LeafHook_##name
