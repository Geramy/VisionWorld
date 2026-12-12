#pragma once

#include <VWLand/Geometry/CityPlace.hpp>

#include <compare>
#include <cstddef>
#include <cstdint>

namespace vw::land {

/// A 16 m square inside a city, the smallest piece of land with rights of its own.
/// It includes its edges with the lowest x and z, but not the other two.
struct Tile {
    static constexpr std::int32_t kSizeMetres = 16;
    static constexpr std::int32_t kPerSide = CityPlace::kSizeMetres / kSizeMetres;
    static constexpr std::size_t kPerCity = std::size_t{kPerSide} * kPerSide;

    /// The position must be valid.
    [[nodiscard]] static Tile containing(const wire::WorldPosition& position) {
        return {.x = static_cast<std::int32_t>(position.local().x()) / kSizeMetres,
                .z = static_cast<std::int32_t>(position.local().z()) / kSizeMetres};
    }

    [[nodiscard]] std::size_t index() const {
        return static_cast<std::size_t>(z) * kPerSide + static_cast<std::size_t>(x);
    }

    [[nodiscard]] auto operator<=>(const Tile&) const = default;

    std::int32_t x = 0;
    std::int32_t z = 0;
};

}  // namespace vw::land
