#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::scan {

/// A picture that is not packed: red, green, blue and how solid, row by row from the top.
struct Pixels {
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::vector<std::array<std::uint8_t, 4>> points;
};

}  // namespace vw::scan
