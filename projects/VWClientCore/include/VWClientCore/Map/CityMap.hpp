#pragma once

#include <VWShared/Land/CityUses.hpp>
#include <VWShared/Land/OwnArea.hpp>

#include <cstdint>
#include <vector>

namespace vw::client {

/// How the large map shows a city. All other ground is free.
enum class CityLook : std::uint8_t {
    /// Some pieces belong to others, and the rest can be claimed.
    PartlyFree = 1,
    /// It belongs to others.
    Taken = 2,
    /// The player or one of their groups has land there.
    Own = 3,
    /// Nobody can claim it.
    KeptForAll = 4,
};

/// The cities around the middle of the large map.
struct CityMap {
    struct City {
        [[nodiscard]] bool operator==(const City&) const = default;

        land::CityPlace place;
        CityLook look{};
    };

    [[nodiscard]] static CityMap of(const land::CityUses& uses,
                                    const std::vector<land::OwnArea>& own_land);

    std::vector<City> cities;
};

}  // namespace vw::client
