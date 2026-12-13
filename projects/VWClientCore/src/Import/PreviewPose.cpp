#include <VWClientCore/Import/PreviewPose.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <utility>

namespace vw::client {
namespace {

using avatar::Vector3;

Vector3 stood_up(const Vector3& v, bool is_tipped) {
    return is_tipped ? Vector3{v.x, v.z, -v.y} : v;
}

Vector3 turned(const Vector3& v, float yaw) {
    const auto c = std::cos(yaw);
    const auto s = std::sin(yaw);
    return {v.x * c + v.z * s, v.y, v.z * c - v.x * s};
}

}  // namespace

Vector3 PreviewPose::size(const PreviewFacts& facts) const {
    const auto size = (facts.high - facts.low) * scale;
    return is_tipped ? Vector3{size.x, size.z, size.y} : size;
}

Vector3 PreviewPose::from_file(const PreviewFacts& facts, const Vector3& point) const {
    const auto low = stood_up(facts.low, is_tipped);
    const auto high = stood_up(facts.high, is_tipped);
    const auto here = stood_up(point, is_tipped);
    const Vector3 from_foot{here.x - (low.x + high.x) / 2, here.y - std::min(low.y, high.y),
                            here.z - (low.z + high.z) / 2};
    return turned(from_foot * scale, yaw);
}

float PreviewPose::meets(const PreviewFacts& facts, const Vector3& from, const Vector3& along,
                         float margin) const {
    constexpr float kMiss = -1.0F;
    const auto sides = size(facts);
    const auto start = turned(from, -yaw);
    const auto way = turned(along, -yaw);
    const std::array<std::array<float, 4>, 3> axes{
        {{start.x, way.x, -sides.x / 2, sides.x / 2}, {start.y, way.y, 0.0F, sides.y},
         {start.z, way.z, -sides.z / 2, sides.z / 2}}};
    float enters = 0.0F;
    float leaves = std::numeric_limits<float>::max();
    for (const auto& [at, speed, low, high] : axes) {
        if (std::abs(speed) < 1e-6F) {
            if (at < low - margin || at > high + margin) {
                return kMiss;
            }
            continue;
        }
        auto first = (low - margin - at) / speed;
        auto last = (high + margin - at) / speed;
        if (first > last) {
            std::swap(first, last);
        }
        enters = std::max(enters, first);
        leaves = std::min(leaves, last);
    }
    return enters <= leaves ? enters : kMiss;
}

}  // namespace vw::client
