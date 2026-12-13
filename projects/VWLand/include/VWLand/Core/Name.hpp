#pragma once

#include <cstddef>
#include <string_view>

namespace vw::land {

inline constexpr std::size_t kMaxNameBytes = 64;

/// True for 1 to 64 bytes that PlainText would leave as they are, without strong RudeWords.
[[nodiscard]] bool is_name(std::string_view text);

}  // namespace vw::land
