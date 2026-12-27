#pragma once

#include "nn/Result.h"
#include "types.h"

// (its connections only know TLS 1.1, which GitHub refuses)
namespace nn::ssl {
nn::Result Initialize();
nn::Result Finalize();
namespace detail {
// from the random number generator of the console
nn::Result GenerateRandomBytes(u8* buffer, size_t size);
} // namespace detail
} // namespace nn::ssl
