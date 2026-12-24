#pragma once

// nndbgPanic - stops the program (C interface). The callers pass no arguments that it uses.

#include "types.h"

extern "C" {
void nndbgPanic();
}
