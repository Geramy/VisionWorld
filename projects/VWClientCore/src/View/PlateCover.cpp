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

/// A name is no further away than what its bearer says.
constexpr float kBehindFromMetres = 0.25F;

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

/// How much shows this far beside something.
float shown_at(float metres) {
    return std::clamp((metres - kGoneWithinMetres) / (kClearFromMetres - kGoneWithinMetres), 0.0F,
                      1.0F);
}

float length(const wire::Vec3& way) { return std::hypot(way.x(), way.y(), way.z()); }

float metres_between(const wire::Vec3& a, const wire::Vec3& b) {
    return std::hypot(a.x() - b.x(), a.y() - b.y(), a.z() - b.z());
}

/// In metres from the edge of `text` to the nearest point of the plate behind it, as the eye
/// sees it. Both are upright, or nearly.
float distance_beside(const PlateCover::Plate& text, const PlateCover::Plate& plate,
                      const wire::Vec3& eye) {
    const RoundTarget surface{.centre = text.centre, .right = text.right, .up = text.up};
    const auto centre = behind(surface, plate.centre, eye);
    const auto right = behind(surface, sum(plate.centre, plate.right), eye);
    const auto up = behind(surface, sum(plate.centre, plate.up), eye);
    if (!centre || !right || !up) {
        return std::numeric_limits<float>::infinity();
    }
    const auto across = std::abs(centre->right) - 1.0F - std::abs(right->right - centre->right);
    const auto above = std::abs(centre->up) - 1.0F - std::abs(up->up - centre->up);
    return std::max(across * length(text.right), above * length(text.up));
}

}  // namespace

float PlateCover::left_of(const Plate& plate, const wire::Vec3& eye) const {
    auto left = 1.0F;
    for (const auto& thing : things_) {
        left = std::min(left, shown_at((distance(thing, plate, eye) - 1.0F) * length(thing.right)));
    }
    for (const auto& [text, opacity] : texts_) {
        if (metres_between(plate.centre, eye) > metres_between(text.centre, eye) + kBehindFromMetres) {
            const auto shown = shown_at(distance_beside(text, plate, eye));
            left = std::min(left, 1.0F - opacity * (1.0F - shown));
        }
    }
    return left;
}

}  // namespace vw::client
