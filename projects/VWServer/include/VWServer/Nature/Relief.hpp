#pragma once

#include <VWServer/Nature/Grid.hpp>

#include <cstddef>
#include <cstdint>

namespace vw::server {

/// The ground of one area while water wears it. The outermost cells are always sea.
struct Relief {
    Relief(double metres_apart, double x, double z, std::size_t side)
        : cell_metres(metres_apart),
          corner_x(x),
          corner_z(z),
          heights(side),
          is_sea(side, 1),
          rise(side),
          softness(side, 1.0F),
          rain(side, 1.0F) {}

    /// What stops the water: the sea takes it at height 0, however deep its bed is.
    [[nodiscard]] float level(std::size_t cell) const {
        return is_sea[cell] != 0 ? 0.0F : heights[cell];
    }

    double cell_metres;
    double corner_x;
    double corner_z;
    /// Metres above the sea.
    Grid<float> heights;
    Grid<std::uint8_t> is_sea;
    Grid<float> rise;
    Grid<float> softness;
    Grid<float> rain;
};

}  // namespace vw::server
