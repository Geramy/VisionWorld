#pragma once

#include <VWShared/Land/CityPlace.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::land {

/// What a map shows of a city. Values are part of the protocol: add new ones at the end.
enum class CityUse : std::uint8_t {
    /// Nobody has claimed it.
    Free,
    /// Its owner let it go while others kept their pieces. The rest can be claimed.
    PartlyFree,
    Owned,
    /// It belongs to all, so nobody can claim it.
    KeptForAll,
};

/// The cities around a place. All other ground is free.
struct CityUses {
    /// More than that is no map of cities any more, but a globe.
    static constexpr std::uint32_t kMostMetres = 100'000;
    /// The nearest ones count.
    static constexpr std::size_t kMostCities = 512;

    struct City {
        [[nodiscard]] bool operator==(const City&) const = default;

        CityPlace place{};
        CityUse use = CityUse::Free;
    };

    [[nodiscard]] bool operator==(const CityUses&) const = default;

    /// The one that is kept for all comes first, then the nearest.
    std::vector<City> cities;
};

}  // namespace vw::land
