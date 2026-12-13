#pragma once

#include <VWLand/Areas/FreeCities.hpp>
#include <VWNature/Land/LandGenerator.hpp>
#include <VWServer/Things/BuildingRules.hpp>

#include <chrono>
#include <cstddef>
#include <cstdint>

namespace vw::server {

/// The settings for who owns land and who may go where.
struct OwnershipRules {
    land::FreeCities free_cities;

    /// The shape of the natural ground that this server makes. To be raised when the same
    /// place gets another height, as claimed cities keep the shape they were claimed with.
    std::uint16_t ground = nature::LandGenerator::kShape;

    /// Each server that shares a database needs a number of its own.
    std::uint16_t server = 1;

    /// What a person may ask for in a row, and after that once in so long.
    std::size_t requests_in_a_row = 60;
    std::chrono::milliseconds time_per_request{1'000};

    /// The same for questions about land, which change nothing.
    std::size_t questions_in_a_row = 20;
    std::chrono::milliseconds time_per_question{200};

    BuildingRules building{};

    /// Someone who may no longer be where they are can walk out for this long.
    std::chrono::seconds time_to_leave{10};
};

}  // namespace vw::server
