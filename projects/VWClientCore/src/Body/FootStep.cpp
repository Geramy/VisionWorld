#include <VWClientCore/Body/FootStep.hpp>

#include <VWClientCore/Body/BodyMath.hpp>

#include <cmath>

namespace vw::client {

using namespace body;

namespace {

/// The part of its way that a foot has made.
float way_at(float progress) {
    return std::lerp(smooth(0.0F, 1.0F, progress), progress, 0.35F);
}

}  // namespace

void FootStep::plant(const Print& print) {
    is_down_ = true;
    now_ = print;
    progress_ = 0.0F;
}

void FootStep::lift_off() {
    is_down_ = false;
    progress_ = 0.0F;
}

void FootStep::swing(float share, const Print& goal) {
    const auto done = way_at(progress_);
    progress_ += share;
    if (progress_ >= 1.0F) {
        plant(goal);
        return;
    }
    // Only a part of what is left, as the goal moves with the body and may change at once.
    const auto part = (way_at(progress_) - done) / (1.0F - done);
    now_ = {mix(now_.place, goal.place, part), now_.turn + shortest_turn(now_.turn, goal.turn) * part};
}

FootStep::Moment FootStep::moment(const Gait& gait, float on_ground, float strength) const {
    Moment found{.print = now_, .is_down = is_down_};
    if (is_down_) {
        const auto strike = 1.0F - smooth(0.0F, 0.17F, on_ground);
        const auto leave = std::pow(std::clamp((on_ground - 0.5F) / 0.5F, 0.0F, 1.0F), 1.8F);
        found.roll = strength * (gait.toe_off * leave - gait.heel_strike * strike);
        found.toes = std::max(found.roll, 0.0F);
        return found;
    }
    const auto fall = 1.0F - smooth(0.0F, 0.55F, progress_);
    const auto reach = smooth(0.6F, 1.0F, progress_);
    found.roll = strength * (gait.toe_off * fall - gait.heel_strike * reach);
    found.toes = strength * gait.toe_off * (1.0F - smooth(0.0F, 0.2F, progress_));
    // Highest early on, while the foot is still behind.
    found.lift = strength * gait.lift_metres * std::pow(std::sin(kPi * std::pow(progress_, 0.75F)), 1.4F);
    found.load = std::max(smooth(0.3F, 1.0F, progress_), 1.0F - smooth(0.0F, 0.3F, progress_));
    return found;
}

}  // namespace vw::client
