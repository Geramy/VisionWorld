#pragma once

#include <VWLand/Areas/FreeCities.hpp>

#include <chrono>
#include <cstddef>
#include <cstdint>

namespace vw::server {

/// The settings for who owns land and who may go where.
struct OwnershipRules {
    land::FreeCities free_cities;

    /// Each server that shares a database needs a number of its own.
    std::uint16_t server = 1;

    /// What a person may ask for in a row, and after that once in so long.
    std::size_t requests_in_a_row = 60;
    std::chrono::milliseconds time_per_request{1'000};

    /// The same for questions about land, which change nothing.
    std::size_t questions_in_a_row = 20;
    std::chrono::milliseconds time_per_question{200};

    /// Someone who may no longer be where they are can walk out for this long.
    std::chrono::seconds time_to_leave{10};
};

}  // namespace vw::server
