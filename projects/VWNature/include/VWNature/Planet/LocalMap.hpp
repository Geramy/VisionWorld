#pragma once

#include <VWShared/Globe/Ball.hpp>
#include <VWShared/Globe/Vector.hpp>

#include <cmath>

namespace vw::nature {

/// A flat map of the land around one place: straight lines from the centre of the planet
/// through a plane that touches it there. True to a hair up to some ten kilometres.
class LocalMap {
public:
    struct Place {
        /// Metres to the east and to the north of the middle.
        double x = 0.0;
        double z = 0.0;
    };

    explicit LocalMap(const globe::Vector& middle) : middle_(middle) {
        // At a pole any way will do for east.
        const auto axis = std::abs(middle.y) < 0.9999 ? globe::Vector{0.0, 1.0, 0.0} : globe::Vector{0.0, 0.0, 1.0};
        east_ = axis.cross(middle).normalized();
        north_ = middle.cross(east_);
    }

    /// For directions on the same side of the planet.
    [[nodiscard]] Place place_of(const globe::Vector& direction) const {
        const auto scale = globe::Ball::kRadiusMetres / direction.dot(middle_);
        return {direction.dot(east_) * scale, direction.dot(north_) * scale};
    }

    /// With length 1.
    [[nodiscard]] globe::Vector direction_at(double x, double z) const {
        return (middle_ * globe::Ball::kRadiusMetres + east_ * x + north_ * z).normalized();
    }

private:
    globe::Vector middle_;
    globe::Vector east_;
    globe::Vector north_;
};

}  // namespace vw::nature
