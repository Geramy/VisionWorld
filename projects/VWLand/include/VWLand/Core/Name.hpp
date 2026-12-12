#pragma once

#include <cstddef>
#include <string_view>

namespace vw::land {

inline constexpr std::size_t kMaxNameBytes = 64;

/// True for 1 to 64 bytes of well-formed UTF-8 without control characters.
[[nodiscard]] bool is_name(std::string_view text);

}  // namespace vw::land
