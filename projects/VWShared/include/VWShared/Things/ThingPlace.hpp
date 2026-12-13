#pragma once

#include <VWShared/Avatar/Vector3.hpp>
#include <VWShared/Globe/Place.hpp>
#include <VWShared/Land/CityPlace.hpp>

#include <cmath>
#include <cstdint>

namespace vw::things {

/// Where the middle of a thing is, in the flat frame of its city: x to the right and z back,
/// both from the corner where they are lowest, and y up from the level of the sea. Whole
/// steps, so that every computer has the same. y is not a height: only CityFrame knows how
/// the frame lies in the world.
struct ThingPlace {
    static constexpr float kStepsPerMetre = static_cast<float>(globe::Place::kStepsPerMetre);
    static constexpr float kCityMetres = land::CityPlace::kSizeMetres;
    /// Deeper and higher there is no land to build on.
    static constexpr float kFurthestUpMetres = 8'000.0F;

    /// `metres` must be somewhere near the city.
    [[nodiscard]] static ThingPlace at(const avatar::Vector3& metres) {
        const auto steps = [](float value) {
            return static_cast<std::int32_t>(std::lround(value * kStepsPerMetre));
        };
        return {.x = steps(metres.x), .y = steps(metres.y), .z = steps(metres.z)};
    }

    [[nodiscard]] avatar::Vector3 metres() const {
        return {static_cast<float>(x) / kStepsPerMetre, static_cast<float>(y) / kStepsPerMetre,
                static_cast<float>(z) / kStepsPerMetre};
    }

    /// Inside the city, and not absurdly high or low.
    [[nodiscard]] bool is_valid() const {
        constexpr auto kSide = static_cast<std::int32_t>(kCityMetres * kStepsPerMetre);
        constexpr auto kUp = static_cast<std::int32_t>(kFurthestUpMetres * kStepsPerMetre);
        return x >= 0 && x < kSide && z >= 0 && z < kSide && y >= -kUp && y <= kUp;
    }

    [[nodiscard]] bool operator==(const ThingPlace&) const = default;

    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t z = 0;
};

}  // namespace vw::things
