#pragma once

#include <VWShared/Core/WorldPosition.hpp>

#include <compare>
#include <cstdint>

namespace vw::land {

/// Where a city lies. A city is one whole sector.
struct CityPlace {
    static constexpr std::int32_t kSizeMetres = 1024;
    static_assert(static_cast<float>(kSizeMetres) == kSectorSizeMetres);

    [[nodiscard]] static CityPlace containing(const wire::WorldPosition& position) {
        return {.x = position.sector_x(), .z = position.sector_z()};
    }

    [[nodiscard]] std::uint64_t packed() const {
        return std::uint64_t{static_cast<std::uint32_t>(x)} << 32U | static_cast<std::uint32_t>(z);
    }

    [[nodiscard]] auto operator<=>(const CityPlace&) const = default;

    std::int32_t x = 0;
    std::int32_t z = 0;
};

}  // namespace vw::land
