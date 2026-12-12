#pragma once

#include <chrono>
#include <cstddef>

namespace vw::land {

/// How many cities people may claim without paying, of those that still exist. 0 means
/// any number. A person can make themselves new keys, so the person alone is no limit.
struct FreeCities {
    static constexpr std::chrono::hours kWindow{1};

    std::size_t per_person = 1;
    std::size_t per_device = 1;
    /// In the whole world.
    std::size_t per_hour = 10;
};

}  // namespace vw::land
