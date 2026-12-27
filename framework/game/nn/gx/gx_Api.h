#pragma once

#include "types.h"

// the graphics library (only what is used is here)
extern "C" {
// what the CPU has written there can be read by the graphics chip
void nngxUpdateBuffer(const void* pData, s32 size);
uptr nngxGetPhysicalAddr(u32 address);
}
