#include <VWClientCore/View/PlateCover.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

namespace vw::client {
namespace {

/// Beside a thing, in metres where it hangs. Each eye is 0.032 m from the middle and sees
/// the thing that much further to one side of the plates.
constexpr float kGoneWithinMetres = 0.035F;
constexpr float kClearFromMetres = 0.085F;

wire::Vec3 sum(const wire::Vec3& a, const wire::Vec3& b) {
    return {a.x() + b.x(), a.y() + b.y(), a.z() + b.z()};
}

std::optional<RoundTarget::Spot> behind(const RoundTarget& thing, const wire::Vec3& point,
                                        const wire::Vec3& eye) {
    const Ray ray{eye, {point.x() - eye.x(), point.y() - eye.y(), point.z() - eye.z()}};
    return thing.hit(ray, std::numeric_limits<float>::infinity());
}

/// From 0 to the near side of something that reaches along `side` from its `centre`.
float gap_along(const RoundTarget::Spot& centre, const RoundTarget::Spot& side) {
    const auto half = std::hypot(side.right, side.up);
    if (half <= 0.0F) {
        return 0.0F;
    }
    const auto away = std::abs(centre.right * side.right + centre.up * side.up) / half;
    return std::max(away - half, 0.0F);
}

/// In radii from the middle of `thing` to the nearest point of the plate, as the eye sees it.
float distance(const RoundTarget& thing, const PlateCover::Plate& plate, const wire::Vec3& eye) {
    const auto centre = behind(thing, plate.centre, eye);
    const auto right = behind(thing, sum(plate.centre, plate.right), eye);
    const auto up = behind(thing, sum(plate.centre, plate.up), eye);
    if (!centre || !right || !up) {
        return std::numeric_limits<float>::infinity();
    }
    return std::hypot(gap_along(*centre, {right->right - centre->right, right->up - centre->up}),
                      gap_along(*centre, {up->right - centre->right, up->up - centre->up}));
}

}  // namespace

float PlateCover::left_of(const Plate& plate, const wire::Vec3& eye) const {
    auto left = 1.0F;
    for (const auto& thing : things_) {
        const auto radius = std::hypot(thing.right.x(), thing.right.y(), thing.right.z());
        const auto metres = (distance(thing, plate, eye) - 1.0F) * radius;
        left = std::min(left, std::clamp((metres - kGoneWithinMetres) /
                                             (kClearFromMetres - kGoneWithinMetres),
                                         0.0F, 1.0F));
    }
    return left;
}

}  // namespace vw::client
