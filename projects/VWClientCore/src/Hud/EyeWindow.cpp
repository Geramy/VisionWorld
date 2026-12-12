#include <VWClientCore/Hud/EyeWindow.hpp>

#include <cmath>

namespace vw::client {
namespace {

float along(const wire::Vec3& axis, const wire::Vec3& v) {
    return axis.x() * v.x() + axis.y() * v.y() + axis.z() * v.z();
}

bool is_same(const wire::Vec3& a, const wire::Vec3& b) {
    return a.x() == b.x() && a.y() == b.y() && a.z() == b.z();
}

}  // namespace

bool EyeWindow::sees(float yaw, float pitch, float metres, float margin) const {
    const wire::Vec3 from_eye{-std::sin(yaw) * std::cos(pitch) * metres - place.x(),
                              std::sin(pitch) * metres - place.y(),
                              -std::cos(yaw) * std::cos(pitch) * metres - place.z()};
    const auto ahead = -along(back, from_eye);
    if (ahead <= 0.0F) {
        return false;
    }
    const auto is_inside = [&](const wire::Vec3& axis, float before, float after) {
        const auto angle = std::atan(along(axis, from_eye) / ahead);
        return angle >= margin - std::atan(before) && angle <= std::atan(after) - margin;
    };
    return is_inside(right, to_left, to_right) && is_inside(up, to_bottom, to_top);
}

bool EyeWindow::operator==(const EyeWindow& other) const {
    return is_same(place, other.place) && is_same(right, other.right) && is_same(up, other.up) &&
           is_same(back, other.back) && to_left == other.to_left && to_right == other.to_right &&
           to_top == other.to_top && to_bottom == other.to_bottom;
}

}  // namespace vw::client
