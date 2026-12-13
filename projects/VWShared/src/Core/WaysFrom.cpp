#include <VWShared/Core/WaysFrom.hpp>

#include <algorithm>
#include <cmath>

namespace vw {
namespace {

using globe::Ball;

constexpr auto kHalfCircle = 3.14159265358979323846;

/// The angle, from 0 to half a circle, whose sine and cosine have this proportion. The
/// functions for it differ between systems.
double angle_of(double sine, double cosine) {
    // Half of the angle has the tangent sine / (1 + cosine). Four times is small enough.
    auto halvings = 0;
    constexpr auto kSmall = 0.02;
    auto tangent = sine / cosine;
    while (!(cosine > 0.0 && tangent < kSmall)) {
        const auto size = std::sqrt(sine * sine + cosine * cosine);
        cosine += size;
        // So near to half a circle that nothing is left to divide by.
        cosine = std::max(cosine, size * 1.0e-12);
        tangent = sine / cosine;
        ++halvings;
    }
    const auto squared = tangent * tangent;
    auto angle = tangent * (1.0 - squared * (1.0 / 3.0 - squared * (1.0 / 5.0 - squared * (1.0 / 7.0 - squared / 9.0))));
    for (; halvings > 0; --halvings) {
        angle *= 2.0;
    }
    return angle;
}

}  // namespace

wire::Vec3 WaysFrom::to(const wire::WorldPosition& goal) const {
    const auto there = place_of(goal);
    const auto way = frame_.from(there);
    const auto climb = static_cast<float>(there.height() - height_);
    const auto level = std::sqrt(way.x * way.x + way.z * way.z);
    if (!(level > 0.0)) {
        // Straight above or below, or on the very other side, where every way is as good.
        const auto is_below = from_centre_ + way.y < 0.0;
        return {0.0F, climb, is_below ? static_cast<float>(kHalfCircle * Ball::kRadiusMetres) : 0.0F};
    }
    const auto along = angle_of(level, from_centre_ + way.y) * Ball::kRadiusMetres / level;
    return {static_cast<float>(way.x * along), climb, static_cast<float>(way.z * along)};
}

}  // namespace vw
