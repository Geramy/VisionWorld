#pragma once

#include <cstddef>

namespace vw::client {

/// The pictures that hold the text of plates, in pixels.
struct Paper {
    /// A plate with one line is this high.
    static constexpr std::size_t kLineHeight = 96;
    /// From one line to the next.
    static constexpr std::size_t kLinePitch = 72;

    std::size_t width;
    std::size_t most_lines;

    [[nodiscard]] constexpr std::size_t height() const { return height_of(most_lines); }
    [[nodiscard]] static constexpr std::size_t height_of(std::size_t lines) {
        return kLineHeight + (lines - 1) * kLinePitch;
    }
};

}  // namespace vw::client
