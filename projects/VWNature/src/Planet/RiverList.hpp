#pragma once

#include <VWNature/Planet/PlanetPlan.hpp>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace vw::nature {

/// Where the rivers of a plan go on, and the arms of its deltas. How much water each cell
/// has, rounded, is kept elsewhere and tells which cells have a river.
struct RiverList {
    [[nodiscard]] static std::vector<std::byte> write(const PlanetPlan& plan,
                                                      const std::vector<std::int32_t>& water);
    /// Fills the rivers, and as many arms as the plan already has.
    static void read(std::span<const std::byte> bytes, const std::vector<std::int32_t>& water,
                     PlanetPlan& plan);
};

}  // namespace vw::nature
