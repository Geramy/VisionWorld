#include <VWClientCore/Land/BareRock.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {

bool BareRock::may_show(std::span<const LandVertex> points, float sea_height) {
    if (points.empty()) {
        return false;
    }
    // The planet bends a little away from what a piece calls up, and cells are not quite square.
    constexpr float kBend = 0.01F;
    float highest = points.front().height;
    float steepest = 0.0F;
    for (const auto& point : points) {
        highest = std::max(highest, point.height);
        steepest = std::max(steepest, point.rise_x * point.rise_x + point.rise_z * point.rise_z);
    }
    const auto upright = 1.0F / std::sqrt(1.0F + steepest) - kBend;
    return upright <= kUpright ||
           highest - sea_height + kNoiseMetres + (1.0F - upright) * kSteepMetres >= kFromMetres;
}

}  // namespace vw::client
