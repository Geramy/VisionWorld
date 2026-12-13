#include <VWScanCore/Model/PlaceModel.hpp>

#include <VWShared/Avatar/Rotation.hpp>

#include <algorithm>
#include <cmath>

namespace vw::scan {
namespace {

using avatar::Rotation;
using avatar::Vector3;

/// The shortest turn that brings `up` to the y axis.
Rotation upright_turn(const Vector3& up) {
    const float w = 1.0F + up.y;
    if (w < 1e-6F) {
        return {1.0F, 0.0F, 0.0F, 0.0F};
    }
    const float length = std::sqrt(up.z * up.z + up.x * up.x + w * w);
    return {-up.z / length, 0.0F, up.x / length, w / length};
}

Vector3 middle_of_bottom(const ModelLevel& level) {
    if (level.points.empty()) {
        return {};
    }
    Vector3 low = level.points.front();
    Vector3 high = low;
    for (const Vector3& point : level.points) {
        low = {std::min(low.x, point.x), std::min(low.y, point.y), std::min(low.z, point.z)};
        high = {std::max(high.x, point.x), high.y, std::max(high.z, point.z)};
    }
    return {(low.x + high.x) / 2.0F, low.y, (low.z + high.z) / 2.0F};
}

}  // namespace

void place_model(std::span<ModelLevel> levels, float metres_per_unit, const Vector3& up) {
    const Rotation turn = upright_turn(up);
    for (ModelLevel& level : levels) {
        for (Vector3& point : level.points) {
            point = turn.turn(point) * metres_per_unit;
        }
        for (Vector3& normal : level.normals) {
            normal = turn.turn(normal);
        }
    }
    if (levels.empty()) {
        return;
    }
    const Vector3 origin = middle_of_bottom(levels.front());
    for (ModelLevel& level : levels) {
        for (Vector3& point : level.points) {
            point = point - origin;
        }
    }
}

}  // namespace vw::scan
