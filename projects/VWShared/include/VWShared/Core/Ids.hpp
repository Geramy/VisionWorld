#pragma once

#include <cstdint>

namespace vw {

/// Distinct types, so one kind of id cannot be passed where another is meant.
enum class PlayerId : std::uint64_t {};
enum class PeerId : std::uint64_t {};

}  // namespace vw
