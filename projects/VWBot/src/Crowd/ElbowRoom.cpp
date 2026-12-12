#include <VWBot/Crowd/ElbowRoom.hpp>

#include <algorithm>
#include <cmath>

namespace vw::bot {
namespace {

/// Leaving is always allowed, also for someone who is already too near.
bool comes_too_near(const wire::Vec3& step, const wire::Vec3& other) {
    const auto after = std::hypot(other.x() - step.x(), other.z() - step.z());
    return after < ElbowRoom::kMetres && after < std::hypot(other.x(), other.z());
}

/// As long as `step`, at a right angle to the way to `other`, on the side it leans to.
wire::Vec3 past(const wire::Vec3& step, const wire::Vec3& other) {
    const auto away = std::hypot(other.x(), other.z());
    if (away <= 0.0F) {
        return step;
    }
    const auto leaning = step.x() * -other.z() + step.z() * other.x();
    const auto size = std::copysign(std::hypot(step.x(), step.z()) / away, leaning);
    return {-other.z() * size, step.y(), other.x() * size};
}

}  // namespace

wire::Vec3 ElbowRoom::around(const wire::Vec3& step, std::span<const wire::Vec3> others) {
    const auto blocks = [&](const wire::Vec3& way) {
        return std::ranges::find_if(others, [&](const auto& other) { return comes_too_near(way, other); });
    };
    const auto first = blocks(step);
    if (first == others.end()) {
        return step;
    }
    const auto sideways = past(step, *first);
    return blocks(sideways) == others.end() ? sideways : wire::Vec3{0.0F, step.y(), 0.0F};
}

}  // namespace vw::bot
