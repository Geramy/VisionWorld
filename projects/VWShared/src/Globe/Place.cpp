#include <VWShared/Globe/Place.hpp>

#include <algorithm>
#include <cmath>

namespace vw::globe {
namespace {

std::int64_t nearest_step(double metres) {
    return static_cast<std::int64_t>(std::floor(metres * Place::kStepsPerMetre + 0.5));
}

/// The tangent of a small angle.
double small_tangent(double angle) {
    const auto squared = angle * angle;
    return angle * (1.0 + squared * (1.0 / 3.0 + squared * (2.0 / 15.0 + squared * (17.0 / 315.0))));
}

/// Turns `from` by `angle` towards `to`, both of length 1 and at a right angle. `angle` must
/// be small.
Vector turned(const Vector& from, const Vector& to, double angle) {
    const auto half = small_tangent(angle / 2.0);
    const auto squared = half * half;
    return (from * (1.0 - squared) + to * (2.0 * half)) * (1.0 / (1.0 + squared));
}

}  // namespace

Place Place::at(const Vector& from_centre) {
    return {nearest_step(from_centre.x), nearest_step(from_centre.y), nearest_step(from_centre.z)};
}

bool Place::is_valid() const {
    constexpr auto kMost = static_cast<std::int64_t>(kFurthestMetres * kStepsPerMetre);
    const auto is_near = [](std::int64_t steps) { return steps >= -kMost && steps <= kMost; };
    return is_near(x) && is_near(y) && is_near(z) &&
           from_centre().length() >= Ball::kRadiusMetres / 2.0;
}

Place Place::moved(const Vector& along, double climb) const {
    auto up = from_centre();
    const auto metres = up.length() + climb;
    up = up.normalized();
    const auto level = along - up * along.dot(up);
    const auto length = level.length();
    if (!(length > 0.0)) {
        return at(up * metres);
    }
    auto ahead = level * (1.0 / length);
    // In parts that are small enough for the tangent, about 70 km each.
    constexpr auto kMostAngle = 0.05;
    const auto angle = length / Ball::kRadiusMetres;
    const auto parts = std::clamp(std::ceil(angle / kMostAngle), 1.0, 1'000.0);
    for (auto part = 0.0; part < parts; ++part) {
        const auto next = turned(up, ahead, angle / parts);
        ahead = turned(ahead, up * -1.0, angle / parts);
        up = next;
    }
    return at(up.normalized() * metres);
}

}  // namespace vw::globe
