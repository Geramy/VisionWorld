#pragma once

#include <VWLand/Things/ThingLimits.hpp>

#include <chrono>
#include <cstddef>

namespace vw::server {

/// The settings for things that people put on land.
struct BuildingRules {
    land::ThingLimits limits;

    /// How far from themselves people can build.
    float reach_metres = 256.0F;
    /// How far people see things.
    float sight_metres = 512.0F;
    /// Until everybody near has surely heard of something new, it stops nobody.
    std::chrono::seconds time_to_hear{3};

    /// What a person may ask for in a row, and after that once in so long.
    std::size_t requests_in_a_row = 60;
    std::chrono::milliseconds time_per_request{200};

    /// How fast each player may receive things.
    std::size_t bytes_per_second = 256 * 1024;
};

}  // namespace vw::server
