#pragma once

#include <VWNature/Planet/Rings.hpp>
#include <VWShared/Globe/Vector.hpp>

#include <cstdint>
#include <vector>

namespace vw::nature {

/// The land of the whole planet in cells of about two kilometres, as it was worked out once:
/// where seas and mountains lie, what the weather is like and where the great rivers run.
/// Everything smaller is made from it on the spot.
struct PlanetPlan {
    /// One stretch of a river, between the middles of two cells.
    struct River {
        std::uint32_t from = 0;
        std::uint32_t to = 0;
        /// Cubic kilometres a year.
        float water = 0.0F;
    };
    /// One stretch of an arm of a delta. These do not keep to cells.
    struct Arm {
        globe::Vector from;
        globe::Vector to;
        float from_metres = 0.0F;
        float to_metres = 0.0F;
        float water = 0.0F;
    };

    explicit PlanetPlan(std::uint32_t quarter)
        : rings(quarter),
          height(rings.cells()),
          warmth(rings.cells()),
          rain(rings.cells()),
          lake(rings.cells()) {}

    /// For everything smaller.
    std::uint64_t seed = 0;
    Rings rings;
    /// Metres above the level of the sea, of the ground.
    std::vector<float> height;
    /// Degrees, where the ground is.
    std::vector<float> warmth;
    /// Metres a year, with what a river brings to its banks.
    std::vector<float> rain;
    /// How deep the water of a lake is, in metres.
    std::vector<float> lake;
    std::vector<River> rivers;
    std::vector<Arm> arms;
};

}  // namespace vw::nature
