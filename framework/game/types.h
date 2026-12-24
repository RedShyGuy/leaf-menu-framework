#pragma once

// The basic types of the game and what every header needs.

#include <cstdarg>
#include <cstddef>
#include <cstring>
#include <cwchar>

using u8 = unsigned char;
using u16 = unsigned short;
using u32 = unsigned int;
using u64 = unsigned long long;
using s8 = signed char;
using s16 = signed short;
using s32 = signed int;
using s64 = signed long long;
using f32 = float;
using f64 = double;

// raw bit patterns (flags, handles, ...)
using bit8 = u8;
using bit16 = u16;
using bit32 = u32;
using bit64 = u64;

using uptr = u32;
using sptr = s32;

// (2 bytes: -fshort-wchar)
using char16 = wchar_t;

// a structure must be as large as in the game
#define ASSERT_SIZE(type, size) static_assert(sizeof(type) == (size))
