#pragma once

#include "types.h"

namespace sead::RuntimeTypeInfo {
// The type information of a class with the runtime type check of sead: one function-local static object per class
// (Root for the base of a hierarchy, Derive for the classes below it), returned by the inline getTypeInfoStatic of
// the class; slot 0 of the class (isKindOf) checks a type against the chain, slot 1 (getTypeInfo) returns the object.
class Interface
{
public:
    Interface() {}
    // whether the class is the one of typeInfo or derives from it
    virtual bool isDerived(const Interface* typeInfo) const = 0;
};
} // namespace sead::RuntimeTypeInfo
