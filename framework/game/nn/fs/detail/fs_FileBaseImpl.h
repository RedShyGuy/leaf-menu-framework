#pragma once

#include "types.h"
#include "nn/util/ADLFireWall/util_NonCopyable.h"

namespace nn::fs::detail {
class FileBaseImpl : public ::nn::util::ADLFireWall::NonCopyable<nn::fs::detail::FileBaseImpl>
{
public:
    FileBaseImpl() {}
};
} // namespace nn::fs::detail
