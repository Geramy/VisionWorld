#include <VWClientCore/Body/Footwork.hpp>

#include <cmath>

namespace vw::client {

using namespace body;

namespace {

/// A step without going anywhere, such as when someone turns.
constexpr float kShiftSeconds = 0.42F;
/// A foot may be this far from its place before it follows.
constexpr float kShiftMetres = 0.14F;
constexpr float kShiftTurn = degrees(38.0F);
/// No leg reaches further than this back or to the side.
constexpr float kLongestMetres = 0.78F;
constexpr float kToesOut = degrees(7.0F);
/// While walking the feet come closer to the line of the way.
constexpr float kWalkingWidth = 0.62F;
constexpr float kRunningWidth = 0.35F;
constexpr float kSmallStep = 0.45F;
constexpr float kSmallRoll = 0.4F;
/// A foot that is still down this much of two steps too long has come down early instead.
constexpr float kLateShare = 0.3F;
/// Two steps take at least and at most this long, also while someone starts or stops.
constexpr float kShortestSeconds = 0.4F;
constexpr float kLongestSeconds = 1.7F;
/// A foot that is late comes down in this time.
constexpr float kLateSeconds = 0.15F;
constexpr float kCatchUpSeconds = 0.08F;
constexpr float kFlatOnGround = 0.3F;
/// Radians a second.
constexpr float kFastestRoll = 16.0F;

float flat_distance(const Vector3& a, const Vector3& b) {
    return std::hypot(a.x - b.x, a.z - b.z);
}

}  // namespace

Footwork::Footwork(const BodyShape& shape, std::uint64_t person)
    : habit_(trait(person, 11)) {
    take_shape(shape);
}

void Footwork::take_shape(const BodyShape& shape) {
    under_hips_ = {shape.place(avatar::Bone::LeftFoot), shape.place(avatar::Bone::RightFoot)};
    for (auto& place : under_hips_) {
        place.y = 0.0F;
    }
}

void Footwork::stand_at(const BodyPlace& place) {
    for (std::size_t foot = 0; foot < steps_.size(); ++foot) {
        steps_[foot].plant(home(place, foot, 1.0F));
        feet_[foot] = {.print = steps_[foot].print()};
    }
    is_walking_ = false;
}

FootStep::Print Footwork::home(const BodyPlace& place, std::size_t foot, float width) const {
    auto under = under_hips_[foot];
    under.x *= width;
    return {place.to_world(under), place.turn() + (foot == 0 ? kToesOut : -kToesOut)};
}

float Footwork::phase_of(std::size_t foot) const {
    const auto phase = phase_ + (foot == 0 ? 0.0F : 0.5F);
    return phase - std::floor(phase);
}

void Footwork::advance(const BodyPlace& place, const Vector3& velocity, const Gait& gait,
                       float seconds) {
    const auto speed = std::hypot(velocity.x, velocity.z) / place.scale;
    // Someone who slows down finishes the step.
    is_walking_ = speed > Gait::kStandingSpeed * (is_walking_ ? 0.7F : 1.0F) && is_walking_;
    if (!is_walking_ && speed > Gait::kStandingSpeed) {
        is_walking_ = true;
        // The foot that is further behind goes first.
        const auto behind = [&](std::size_t foot) {
            const auto to_foot = steps_[foot].print().place - place.feet;
            return to_foot.x * velocity.x + to_foot.z * velocity.z;
        };
        const auto favour = (habit_ - 0.5F) * 0.05F * speed * place.scale * place.scale;
        const auto is_left = behind(0) < behind(1) + favour;
        phase_ = gait.ground_share + (is_left ? 0.0F : 0.5F);
        phase_ -= std::floor(phase_);
    }
    if (is_walking_) {
        walk(place, velocity, gait, seconds);
    } else {
        shift_feet(place, seconds);
    }
    hold_feet(place, velocity, gait, seconds);
}

void Footwork::walk(const BodyPlace& place, const Vector3& velocity, const Gait& gait,
                    float seconds) {
    const auto speed = std::hypot(velocity.x, velocity.z) / place.scale;
    const auto cycle_seconds =
        std::clamp(gait.cycle_metres / speed, kShortestSeconds, kLongestSeconds) * (0.96F + 0.08F * habit_);
    const auto on_time = seconds / cycle_seconds;
    const auto passed =
        on_time + std::min(catch_up(place, velocity, gait) * share_of_way(seconds, kCatchUpSeconds), on_time);
    phase_ += passed;
    phase_ -= std::floor(phase_);

    const auto ahead = velocity * (gait.lead_metres / speed);
    const auto width = std::lerp(std::lerp(1.0F, kWalkingWidth, gait.effort), kRunningWidth, gait.running);
    for (std::size_t foot = 0; foot < steps_.size(); ++foot) {
        auto& step = steps_[foot];
        const auto phase = phase_of(foot);
        const bool should_be_down = phase < gait.ground_share;
        if (step.is_down()) {
            const auto away = flat_distance(step.print().place, place.feet) / place.scale;
            if ((!should_be_down && phase < gait.ground_share + kLateShare) || away > kLongestMetres) {
                step.lift_off();
            } else {
                continue;
            }
        }
        const auto seconds_left = should_be_down ? 0.0F : (1.0F - phase) * cycle_seconds;
        auto goal = home(place, foot, width);
        goal.place = goal.place + velocity * seconds_left + ahead;
        step.swing(passed / (1.0F - gait.ground_share) + (should_be_down ? seconds / kLateSeconds : 0.0F), goal);
    }
}

float Footwork::catch_up(const BodyPlace& place, const Vector3& velocity, const Gait& gait) const {
    const auto speed = std::hypot(velocity.x, velocity.z);
    auto furthest = 0.0F;
    for (std::size_t foot = 0; foot < steps_.size(); ++foot) {
        const auto phase = phase_of(foot);
        if (!steps_[foot].is_down() || phase > gait.ground_share) {
            continue;
        }
        const auto to_foot = steps_[foot].print().place - place.feet;
        const auto ahead = (to_foot.x * velocity.x + to_foot.z * velocity.z) / (speed * place.scale);
        const auto belongs = std::min((gait.lead_metres - ahead) / gait.cycle_metres, gait.ground_share);
        furthest = std::max(furthest, belongs - phase);
    }
    return furthest;
}

void Footwork::shift_feet(const BodyPlace& place, float seconds) {
    std::array<float, 2> wrong{};
    for (std::size_t foot = 0; foot < steps_.size(); ++foot) {
        const auto goal = home(place, foot, 1.0F);
        if (!steps_[foot].is_down()) {
            steps_[foot].swing(seconds / kShiftSeconds, goal);
            return;
        }
        const auto& print = steps_[foot].print();
        wrong[foot] = flat_distance(print.place, goal.place) / place.scale / kShiftMetres +
                      std::abs(shortest_turn(print.turn, goal.turn)) / kShiftTurn;
    }
    const std::size_t worst = wrong[0] >= wrong[1] ? 0 : 1;
    if (wrong[worst] > 1.0F) {
        steps_[worst].lift_off();
    }
}

void Footwork::hold_feet(const BodyPlace& place, const Vector3& velocity, const Gait& gait, float seconds) {
    for (std::size_t foot = 0; foot < steps_.size(); ++foot) {
        const auto last = feet_[foot];
        auto& now = feet_[foot];
        if (is_walking_) {
            const auto phase = phase_of(foot);
            // A foot may come down a moment before its phase begins again.
            const auto on_ground = phase > gait.ground_share + kLateShare ? 0.0F : phase / gait.ground_share;
            now = steps_[foot].moment(gait, std::min(on_ground, 1.0F), 1.0F);
            // Nobody pushes off with a foot that is still in front of them.
            const auto to_foot = steps_[foot].print().place - place.feet;
            if (to_foot.x * velocity.x + to_foot.z * velocity.z > 0.0F) {
                now.roll = std::min(now.roll, 0.0F);
                now.toes = 0.0F;
            }
        } else {
            auto small = Gait::at(1.0F);
            // The heel comes up first only to step forward, not to bring a foot back.
            const auto in_front = place.to_body(steps_[foot].print().place).z;
            small.toe_off *= kSmallRoll * (1.0F - smooth(0.02F, 0.08F, in_front));
            small.heel_strike = 0.0F;
            now = steps_[foot].moment(small, kFlatOnGround, kSmallStep);
        }
        // Whoever starts or stops in the middle of a step does not jerk the foot.
        const auto furthest = kFastestRoll * seconds;
        now.roll = std::clamp(now.roll, last.roll - furthest, last.roll + furthest);
        now.toes = std::clamp(now.toes, last.toes - furthest, last.toes + furthest);
    }
}

}  // namespace vw::client
