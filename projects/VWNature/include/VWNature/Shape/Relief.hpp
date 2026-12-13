#pragma once

#include <VWNature/Shape/Grid.hpp>

#include <cstddef>
#include <cstdint>

namespace vw::nature {

/// The ground of one area while water wears it. The outermost cells are never land.
struct Relief {
    /// The level of cells that take no water: behind them begins another area.
    static constexpr float kWall = 1.0e9F;

    Relief(double metres_apart, double x, double z, std::size_t side)
        : cell_metres(metres_apart),
          corner_x(x),
          corner_z(z),
          heights(side),
          is_sea(side, 1),
          still(side),
          rise(side),
          softness(side, 1.0F),
          rain(side, 1.0F) {}

    /// What stops the water: the sea takes it at its level, however deep its bed is.
    [[nodiscard]] float level(std::size_t cell) const {
        return is_sea[cell] != 0 ? still[cell] : heights[cell];
    }
    [[nodiscard]] bool takes_water(std::size_t cell) const {
        return is_sea[cell] != 0 && still[cell] < kWall;
    }

    double cell_metres;
    double corner_x;
    double corner_z;
    /// Metres above the sea.
    Grid<float> heights;
    /// Also great rivers and lakes that were there before, and walls.
    Grid<std::uint8_t> is_sea;
    /// Of cells that are no land, in metres above the sea.
    Grid<float> still;
    Grid<float> rise;
    Grid<float> softness;
    Grid<float> rain;
};

}  // namespace vw::nature
