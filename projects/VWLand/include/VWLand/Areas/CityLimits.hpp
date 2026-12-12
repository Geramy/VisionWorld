#pragma once

namespace vw::land {

/// What nobody may go beyond in a city, not even on their own parcel.
struct CityLimits {
    /// The widest range that a city may choose.
    static constexpr float kDeepestMetres = -1'000.0F;
    static constexpr float kHighestMetres = 4'000.0F;
    static constexpr float kHighestBuildMetres = 1'000.0F;

    [[nodiscard]] bool is_valid() const {
        return lowest_ground_metres >= kDeepestMetres &&
               highest_ground_metres <= kHighestMetres &&
               lowest_ground_metres < highest_ground_metres && highest_build_metres >= 0.0F &&
               highest_build_metres <= kHighestBuildMetres;
    }

    [[nodiscard]] bool operator==(const CityLimits&) const = default;

    /// How far terraforming may lower and raise the land, as heights in the world.
    float lowest_ground_metres = -100.0F;
    float highest_ground_metres = 1'000.0F;
    /// Above the ground. Everyone may fly higher than this, over any land.
    float highest_build_metres = 500.0F;
};

}  // namespace vw::land
