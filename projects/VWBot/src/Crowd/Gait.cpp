#include <VWBot/Crowd/Gait.hpp>

#include <algorithm>
#include <cmath>

namespace vw::bot {
namespace {

constexpr float kFullTurn = 2.0F * std::numbers::pi_v<float>;
/// How much of the push of the legs may go into turning. The rest is left for braking.
constexpr float kTurningShare = 0.9F;
/// Nobody stands still to turn, or their body would jump round at the next step.
constexpr float kSlowestTurning = 0.1F;

}  // namespace

wire::Vec3 Gait::towards(const wire::Vec3& wanted, float seconds) {
    if (seconds <= 0.0F) {
        return {};
    }
    const auto wanted_speed = std::hypot(wanted.x(), wanted.z());
    const auto push = kMetresPerSecondSquared * seconds;
    auto turn = 0.0F;
    auto goal = 0.0F;
    if (wanted_speed > 0.0F) {
        const auto wanted_heading = std::atan2(wanted.z(), wanted.x());
        if (!has_heading_) {
            heading_ = wanted_heading;
            has_heading_ = true;
        }
        const auto left_to_turn = std::remainder(wanted_heading - heading_, kFullTurn);
        goal = wanted_speed * std::max(std::cos(left_to_turn), kSlowestTurning);
        const auto most = std::min(kRadiansPerSecond * seconds,
                                   kTurningShare * push / std::max(speed_, 0.01F));
        turn = std::clamp(left_to_turn, -most, most);
    }
    heading_ = std::remainder(heading_ + turn, kFullTurn);
    const auto sideways = speed_ * turn;
    const auto push_left = std::sqrt(std::max(push * push - sideways * sideways, 0.0F));
    speed_ += std::clamp(goal - speed_, -push_left, push_left);
    const auto now = velocity();
    return {now.x() * seconds, wanted.y() * seconds, now.z() * seconds};
}

wire::Vec3 Gait::velocity() const {
    return {speed_ * std::cos(heading_), 0.0F, speed_ * std::sin(heading_)};
}

}  // namespace vw::bot
