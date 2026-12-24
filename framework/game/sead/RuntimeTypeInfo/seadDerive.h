#pragma once

#include "types.h"
#include "sead/RuntimeTypeInfo/seadInterface.h"

namespace sead::RuntimeTypeInfo {
// The type information of a class below BaseType (BaseType::getTypeInfoStatic gives the one of the
// base). The copies of isDerived are with the other template instances (0x8288A4..); they are
// instantiated next to the class that derives from BaseType.
template <typename BaseType>
class Derive : public Interface
{
public:
    Derive() {}
    virtual bool isDerived(const Interface* typeInfo) const
    {
        if (this == typeInfo) {
            return true;
        }
        return BaseType::getTypeInfoStatic()->isDerived(typeInfo);
    }
};
} // namespace sead::RuntimeTypeInfo
