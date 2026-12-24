#include <cstddef>

extern "C" {
void __aeabi_memcpy(void* dest, const void* src, size_t size);

// GCC relies on the result being dest (C standard) and goes on with it. The memcpy of the game is __aeabi_memcpy of ARMCC:
// it leaves the end of the copy in r0.
void* memcpy(void* dest, const void* src, size_t size)
{
    __aeabi_memcpy(dest, src, size);
    return dest;
}
}
