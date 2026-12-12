#include <VWClientCore/View/RoundTarget.hpp>

#include <cmath>

namespace vw::client {
namespace {

float dot(const wire::Vec3& a, const wire::Vec3& b) {
    return a.x() * b.x() + a.y() * b.y() + a.z() * b.z();
}

wire::Vec3 cross(const wire::Vec3& a, const wire::Vec3& b) {
    return {a.y() * b.z() - a.z() * b.y(), a.z() * b.x() - a.x() * b.z(),
            a.x() * b.y() - a.y() * b.x()};
}

}  // namespace

std::optional<RoundTarget::Spot> RoundTarget::hit(const Ray& ray, float margin) const {
    const auto facing = cross(right, up);
    const auto towards = dot(ray.direction, facing);
    const wire::Vec3 gap{centre.x() - ray.origin.x(), centre.y() - ray.origin.y(),
                         centre.z() - ray.origin.z()};
    // The front is where `facing` points, so a look at it goes the other way.
    if (towards >= 0.0F) {
        return std::nullopt;
    }
    const auto metres = dot(gap, facing) / towards;
    if (metres <= 0.0F) {
        return std::nullopt;
    }
    const wire::Vec3 from_centre{ray.direction.x() * metres - gap.x(),
                                 ray.direction.y() * metres - gap.y(),
                                 ray.direction.z() * metres - gap.z()};
    const Spot spot{dot(from_centre, right) / dot(right, right), dot(from_centre, up) / dot(up, up)};
    return std::hypot(spot.right, spot.up) <= 1.0F + margin ? std::optional{spot} : std::nullopt;
}

}  // namespace vw::client
