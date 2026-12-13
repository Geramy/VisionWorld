#pragma once

#include <VWShared/Globe/Ball.hpp>

#include <compare>
#include <cstdint>

namespace vw::globe {

/// A point on the planet, in its air or in space around it: whole steps from the centre, in
/// the axes of the planet. Every point is as good as any other, the poles too.
struct Place {
    static constexpr double kStepsPerMetre = 65'536.0;
    /// Further out nobody is. Far enough for orbits, near enough for exact sums.
    static constexpr double kFurthestMetres = 1.0e9;

    /// The nearest point that can be written down.
    [[nodiscard]] static Place at(const Vector& from_centre);
    /// `direction` from the centre has length 1.
    [[nodiscard]] static Place above(const Vector& direction, double height_metres) {
        return at(direction * (Ball::kRadiusMetres + height_metres));
    }

    /// Exact, so that at() gives the same place again.
    [[nodiscard]] constexpr Vector from_centre() const {
        return {static_cast<double>(x) / kStepsPerMetre, static_cast<double>(y) / kStepsPerMetre,
                static_cast<double>(z) / kStepsPerMetre};
    }
    /// The direction away from the centre, with length 1. Its y is the sine of the latitude.
    [[nodiscard]] Vector up() const { return from_centre().normalized(); }
    /// Metres above the level of the sea.
    [[nodiscard]] double height() const { return from_centre().length() - Ball::kRadiusMetres; }

    /// False for what no honest program sends: too far out, or so deep inside the planet
    /// that there is hardly an up.
    [[nodiscard]] bool is_valid() const;

    /// The straight way from `a` to `b` is b - a, in metres and exact.
    [[nodiscard]] friend constexpr Vector operator-(const Place& to, const Place& from) {
        return {static_cast<double>(to.x - from.x) / kStepsPerMetre,
                static_cast<double>(to.y - from.y) / kStepsPerMetre,
                static_cast<double>(to.z - from.z) / kStepsPerMetre};
    }
    [[nodiscard]] auto operator<=>(const Place&) const = default;

    /// Goes `along` the ground in a great circle, which is straight on for whoever walks it,
    /// and `climb` metres up. What points up or down in `along` does not count. The
    /// length of the way is measured at the level of the sea.
    [[nodiscard]] Place moved(const Vector& along, double climb) const;

    std::int64_t x = 0;
    std::int64_t y = 0;
    std::int64_t z = 0;
};

}  // namespace vw::globe
