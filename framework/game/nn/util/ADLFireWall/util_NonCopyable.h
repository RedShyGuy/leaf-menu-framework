#pragma once

#include "types.h"

namespace nn::util::ADLFireWall {
// The base of the classes that cannot be copied (empty; the copy constructor and the assignment
// are private and not defined, like nn::nex::NonCopyable). The template argument is the derived
// class, so that each class gets its own empty base.
template <typename T0>
class NonCopyable
{
protected:
    NonCopyable() {}

private:
    NonCopyable(const NonCopyable& other);
};
} // namespace nn::util::ADLFireWall
