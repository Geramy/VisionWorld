#pragma once

#include <cstddef>
#include <string_view>

namespace vw::land {

inline constexpr std::size_t kMaxNameBytes = 64;

[[nodiscard]] inline bool is_name(std::string_view text) {
    return !text.empty() && text.size() <= kMaxNameBytes;
}

}  // namespace vw::land
