#pragma once

#include <cstdint>

namespace vw {

/// How a visible companion relates to the player who sees it.
enum class CompanionRole : std::uint8_t { None, Other, Own };

}  // namespace vw
