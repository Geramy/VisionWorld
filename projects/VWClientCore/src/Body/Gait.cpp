#include <VWClientCore/Body/Gait.hpp>

#include <VWClientCore/Body/BodyMath.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {

using namespace body;

namespace {

/// Two steps never take longer than this, however slowly someone goes.
constexpr float kSlowestSeconds = 1.7F;
/// A foot stays on the ground no longer than the body takes for this way, as the leg ends there.
constexpr float kReachAhead = 0.8F;
constexpr float kReachOtherwise = 0.45F;

}  // namespace

Gait Gait::at(float speed, float ahead) {
    const auto effort = smooth(0.0F, 1.0F, speed);
    const auto running = smooth(1.9F, 2.7F, speed);
    // People lengthen their steps as they go faster, and hardly take more of them.
    const auto usual = std::clamp(0.72F + 0.52F * speed, 0.2F, std::max(kSlowestSeconds * speed, 0.2F));
    // Backwards and sideways the steps are shorter, and the foot comes down flat.
    const auto otherwise = smooth(0.1F, 0.8F, 1.0F - ahead);
    const auto cycle = usual * std::lerp(1.0F, 0.62F, otherwise);
    const auto share = std::min(std::lerp(0.62F, 0.36F, running),
                                std::lerp(kReachAhead, kReachOtherwise, otherwise) / cycle);
    return {.effort = effort,
            .running = running,
            .cycle_metres = cycle,
            .ground_share = share,
            .lead_metres = cycle * share * std::lerp(std::lerp(0.38F, 0.26F, running), 0.5F, otherwise),
            .lift_metres = std::lerp(0.03F + 0.05F * effort, 0.14F + 0.035F * speed, running),
            .heel_strike = degrees(std::lerp(18.0F, 6.0F, running)) * effort * (1.0F - otherwise),
            .toe_off = degrees(std::lerp(58.0F, 62.0F, running)) * effort * (1.0F - 0.6F * otherwise)};
}

}  // namespace vw::client
