#pragma once

#include "types.h"

namespace sead {
template <typename T> struct MakeUnsigned;

// A string with a vtable: a pointer to the characters.
template <typename T>
class SafeStringBase
{
public:
    // the iterator over the characters (the parsers of StringUtil walk with it)
    class iterator
    {
    public:
        explicit iterator(const SafeStringBase* string) : mString(string), mIndex(0) {}
        virtual ~iterator() {}

        const SafeStringBase* mString; // 0x04
        s32 mIndex;                    // 0x08
    };

    // the longest string whose length is counted (getLength gives 0 above it)
    static const s32 MAX_LENGTH = 0x80000;

    SafeStringBase(const T* str) : mStringTop(str) {}
    virtual ~SafeStringBase() {}
    // makes sure the characters end with a null character (nothing to do for a string literal)
    virtual void assureTerminationImpl_() const {}

    // the terminated characters
    const T* getCString() const
    {
        assureTerminationImpl_();
        return mStringTop;
    }

    // whether the string has no characters
    bool isEmpty() const { return mStringTop[0] == s_NullChar; }

    // the number of characters before the null character, 0 for a string longer than MAX_LENGTH
    s32 getLength() const
    {
        assureTerminationImpl_();
        s32 length = 0;
        while (mStringTop[length] != s_NullChar) {
            length++;
            if (length > MAX_LENGTH) {
                break;
            }
        }
        if (length > MAX_LENGTH) {
            return 0;
        }
        return length;
    }

    // the character at index; the null character outside the string (its end included)
    const T& at(s32 index) const
    {
        s32 length = getLength();
        if (index < 0 || index > length) {
            return s_NullChar;
        }
        return mStringTop[index];
    }
    s32 compare(const SafeStringBase& str) const
    {
        const T* a = getCString();
        const T* b = str.getCString();
        if (a == b) {
            return 0;
        }
        for (s32 i = 0; i < MAX_LENGTH; i++) {
            if (a[i] == s_NullChar && b[i] == s_NullChar) {
                return 0;
            }
            if (a[i] == s_NullChar) {
                return -1;
            }
            if (b[i] == s_NullChar) {
                return 1;
            }
            typedef typename MakeUnsigned<T>::Type U;
            if (static_cast<U>(a[i]) < static_cast<U>(b[i])) {
                return -1;
            }
            if (static_cast<U>(a[i]) > static_cast<U>(b[i])) {
                return 1;
            }
        }
        return 0;
    }
    s32 compare(const SafeStringBase& str, s32 n) const
    {
        const T* a = getCString();
        const T* b = str.getCString();
        if (a == b) {
            return 0;
        }
        if (n > MAX_LENGTH) {
            n = MAX_LENGTH;
        }
        for (s32 i = 0; i < n; i++) {
            if (a[i] == s_NullChar && b[i] == s_NullChar) {
                return 0;
            }
            if (a[i] == s_NullChar) {
                return -1;
            }
            if (b[i] == s_NullChar) {
                return 1;
            }
            typedef typename MakeUnsigned<T>::Type U;
            if (static_cast<U>(a[i]) < static_cast<U>(b[i])) {
                return -1;
            }
            if (static_cast<U>(a[i]) > static_cast<U>(b[i])) {
                return 1;
            }
        }
        return 0;
    }
    bool include(const SafeStringBase& str) const
    {
        s32 length = getLength();
        s32 strLength = str.getLength();
        s32 index = -1;
        for (s32 i = 0; i <= length - strLength; i++) {
            if (SafeStringBase(mStringTop + i).compare(str, strLength) == 0) {
                index = i;
                break;
            }
        }
        return index != -1;
    }
    // whether the character c is in the string
    bool include(T c) const
    {
        const T* top = getCString();
        for (s32 i = 0; i <= MAX_LENGTH; i++) {
            if (top[i] == s_NullChar) {
                return false;
            }
            if (top[i] == c) {
                return true;
            }
        }
        return false;
    }
    // the null character of the type (in .rodata)
    static const T s_NullChar;

    const T* mStringTop; // 0x04
};
} // namespace sead
