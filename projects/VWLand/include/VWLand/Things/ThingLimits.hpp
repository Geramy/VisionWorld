#pragma once

#include <VWShared/Things/ImportLimits.hpp>

#include <cstdint>

namespace vw::land {

/// How much may stand on each square of 32 m, so that everyone can still see it all
/// smoothly. Whichever is reached first counts.
struct ThingLimits {
    std::uint32_t things = 100;
    /// Of the finest picture of each.
    std::uint32_t triangles = things::ImportLimits::kPlacedTriangles;
};

}  // namespace vw::land
