#pragma once

#include "types.h"
#include "sead/RuntimeTypeInfo/seadInterface.h"

namespace sead::RuntimeTypeInfo {
// The type information of the base of a hierarchy.
class Root : public ::sead::RuntimeTypeInfo::Interface
{
public:
    Root() {}
    virtual bool isDerived(const Interface* typeInfo) const;
};
} // namespace sead::RuntimeTypeInfo
