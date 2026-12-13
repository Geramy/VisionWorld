#include <VWClientCore/Look/Turntable.hpp>

#include <VWClientCore/Body/BodyMath.hpp>

#include <algorithm>

namespace vw::client {
namespace {

/// Once around in 24 seconds.
constexpr float kRadiansPerSecond = body::kFullTurn / 24.0F;
constexpr float kSecondsToSpeedUp = 1.0F;

}  // namespace

void Turntable::turn(float angle) {
    if (angle != 0.0F) {
        angle_ = body::shortest_turn(0.0F, angle_ + angle);
        speed_ = 0.0F;
        wait_ = kWaitAfterHand;
    }
}

void Turntable::advance(float seconds) {
    if (wait_ > 0.0F) {
        wait_ -= seconds;
        return;
    }
    speed_ = std::min(speed_ + kRadiansPerSecond * seconds / kSecondsToSpeedUp, kRadiansPerSecond);
    angle_ = body::shortest_turn(0.0F, angle_ + speed_ * seconds);
}

}  // namespace vw::client
