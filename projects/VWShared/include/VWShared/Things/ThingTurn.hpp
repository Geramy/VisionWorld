#pragma once

#include <VWShared/Avatar/Rotation.hpp>

#include <cstdint>

namespace vw::things {

/// How a thing is turned against the axes of its city, in whole numbers.
struct ThingTurn {
    static constexpr float kOne = 32'767.0F;

    /// The nearest that can be written down. `rotation` need not have length 1.
    [[nodiscard]] static ThingTurn of(const avatar::Rotation& rotation);
    /// About the upright axis.
    [[nodiscard]] static ThingTurn about_up(float radians);

    /// With length 1. Only sums, products and roots make it, so it is the same everywhere.
    [[nodiscard]] avatar::Rotation rotation() const;

    /// False for what of() never makes, up to rounding.
    [[nodiscard]] bool is_valid() const;

    [[nodiscard]] bool operator==(const ThingTurn&) const = default;

    std::int16_t x = 0;
    std::int16_t y = 0;
    std::int16_t z = 0;
    /// Never below 0, as the opposite numbers turn the same way.
    std::int16_t w = 32'767;
};

}  // namespace vw::things
