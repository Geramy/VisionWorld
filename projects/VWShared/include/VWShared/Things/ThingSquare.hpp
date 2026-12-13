#pragma once

#include <VWShared/Land/CityPlace.hpp>
#include <VWShared/Things/ThingPlace.hpp>

#include <compare>
#include <cstdint>

namespace vw::things {

/// A square of 128 m in a city. The server tells about things square by square. A thing
/// belongs to the one that its middle is in.
struct ThingSquare {
    static constexpr std::int32_t kSizeMetres = 128;
    static constexpr std::int32_t kPerSide = land::CityPlace::kSizeMetres / kSizeMetres;
    static constexpr std::int32_t kPerCity = kPerSide * kPerSide;

    /// The place must be valid.
    [[nodiscard]] static ThingSquare containing(const land::CityPlace& city,
                                                const ThingPlace& place) {
        constexpr auto kSteps = static_cast<std::int32_t>(ThingPlace::kStepsPerMetre) * kSizeMetres;
        return {.city = city, .x = place.x / kSteps, .z = place.z / kSteps};
    }

    [[nodiscard]] std::int32_t index() const { return z * kPerSide + x; }
    [[nodiscard]] static ThingSquare from_index(const land::CityPlace& city, std::int32_t index) {
        return {.city = city, .x = index % kPerSide, .z = index / kPerSide};
    }

    [[nodiscard]] auto operator<=>(const ThingSquare&) const = default;

    land::CityPlace city{};
    std::int32_t x = 0;
    std::int32_t z = 0;
};

}  // namespace vw::things
