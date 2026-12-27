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

// For BearSSL, only a few bytes each. (volatile: else GCC makes a call of the function itself out of the loop)
void* memmove(void* dest, const void* src, size_t size)
{
    volatile char* to = static_cast<char*>(dest);
    const char* from = static_cast<const char*>(src);
    if (to < from) {
        for (size_t i = 0; i < size; i++) {
            to[i] = from[i];
        }
    } else {
        while (size-- != 0) {
            to[size] = from[size];
        }
    }
    return dest;
}

size_t strlen(const char* text)
{
    const volatile char* end = text;
    while (*end != 0) {
        end++;
    }
    return end - text;
}
}
