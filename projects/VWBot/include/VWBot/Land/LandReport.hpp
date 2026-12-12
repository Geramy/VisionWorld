#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace vw::bot {

/// How the land that one bot was given held up.
struct LandReport {
    /// What went wrong, or nothing.
    [[nodiscard]] std::optional<std::string> problem() const;

    std::size_t chunks = 0;
    std::uint32_t steps_without_ground = 0;
    std::size_t gaps = 0;
    std::uint32_t repeats = 0;
    bool is_surrounded = true;
    /// Chunks that another bot knows with other heights.
    std::size_t differences = 0;
};

}  // namespace vw::bot
