#pragma once

#include "Dice.hpp"
#include "RingNet.hpp"

#include <VWNature/Planet/PlanetPlan.hpp>

#include <cstdint>
#include <vector>

namespace vw::planet_maker {

/// A planet while it is being made. Every value belongs to a cell.
struct World {
    static constexpr std::uint32_t kNowhere = 0xFFFF'FFFFU;

    World(std::uint64_t seed, std::uint32_t quarter)
        : dice(seed),
          net(quarter),
          height(net.cells()),
          warmth(net.cells()),
          rain(net.cells()),
          lake(net.cells()),
          water(net.cells()),
          green(net.cells()),
          below(net.cells(), kNowhere) {}

    [[nodiscard]] bool is_land(std::uint32_t cell) const { return height[cell] > 0.0F; }

    Dice dice;
    RingNet net;
    /// Metres above the level of the sea.
    std::vector<float> height;
    /// Degrees.
    std::vector<float> warmth;
    /// Metres a year.
    std::vector<float> rain;
    /// How deep a lake is, in metres.
    std::vector<float> lake;
    /// What flows through, in millions of cubic metres a year.
    std::vector<float> water;
    /// What a river adds to the rain on its banks.
    std::vector<float> green;
    /// Where the water of a cell of land goes.
    std::vector<std::uint32_t> below;
    /// All cells of land, each after the one below it.
    std::vector<std::uint32_t> upwards;
    std::vector<nature::PlanetPlan::Arm> arms;
};

}  // namespace vw::planet_maker
