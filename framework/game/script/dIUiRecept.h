#pragma once

#include "types.h"
#include "script/dIRecept.h"

namespace script {
class UiSystem;

// The recept of the texts of the user interface (UiMgr::Begin); slot and.
class IUiRecept : public ::script::IRecept
{
public:
    IUiRecept() = delete; // (the class is larger, only what is used is here)
    UiSystem* m_pOwner; // 0x04 (set by UiMgr::Begin)
};
} // namespace script
