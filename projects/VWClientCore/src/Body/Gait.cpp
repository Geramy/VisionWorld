#include <VWClientCore/Body/Gait.hpp>

#include <VWClientCore/Body/BodyMath.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {

using namespace body;

namespace {

/// Two steps never take longer than this, however slowly someone goes.
constexpr float kSlowestSeconds = 1.7F;

}  // namespace

Gait Gait::at(float speed) {
    const auto effort = smooth(0.0F, 1.0F, speed);
    const auto running = smooth(1.9F, 2.7F, speed);
    // People lengthen their steps as they go faster, and hardly take more of them.
    const auto cycle = std::clamp(0.72F + 0.52F * speed, 0.2F, std::max(kSlowestSeconds * speed, 0.2F));
    const auto share = std::lerp(0.62F, 0.36F, running);
    return {.effort = effort,
            .running = running,
            .cycle_metres = cycle,
            .ground_share = share,
            .lead_metres = cycle * share * std::lerp(0.38F, 0.26F, running),
            .lift_metres = std::lerp(0.03F + 0.05F * effort, 0.14F + 0.035F * speed, running),
            .heel_strike = degrees(std::lerp(18.0F, 6.0F, running)) * effort,
            .toe_off = degrees(std::lerp(58.0F, 62.0F, running)) * effort};
}

}  // namespace vw::client
