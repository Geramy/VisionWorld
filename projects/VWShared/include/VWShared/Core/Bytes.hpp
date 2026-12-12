#pragma once

#include <cstddef>
#include <span>
#include <vector>

namespace vw {

using ByteView = std::span<const std::byte>;
using ByteBuffer = std::vector<std::byte>;

}  // namespace vw
