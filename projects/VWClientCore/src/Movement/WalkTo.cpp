#include <VWClientCore/Movement/WalkTo.hpp>

#include <VWClientCore/Body/BodyMath.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

/// Nobody holds their head quite still, nor quite at what they look at.
constexpr float kLeastFreeTurn = body::degrees(12.0F);
/// People glance around while they walk, which must not lose them the goal.
constexpr float kLeaveGoal = body::degrees(20.0F);

/// Yaw 0 faces -z and grows to the left.
float yaw_towards(float x, float z) {
    return std::atan2(-x, -z);
}

/// Forwards and to the right of a head that faces `yaw`, so that they go along `way`.
WalkInput along(float way, float yaw, float share) {
    const auto right = yaw - way;
    return {.right = std::sin(right) * share, .forward = std::cos(right) * share, .keeps_way = true};
}

}  // namespace

void WalkTo::begin(const WalkGoal& goal, const PlayerStance& in_world, bool runs) {
    *this = {};
    goal_ = goal;
    runs_ = runs;
    head_yaw_ = in_world.yaw;
    const auto off = std::abs(body::shortest_turn(goal.yaw, in_world.yaw));
    free_turn_ = std::max(off, kLeastFreeTurn);
    if (!goal.place) {
        state_ = State::Steering;
    } else if (goal.player == PlayerId{} &&
               std::hypot(goal.place->x - in_world.x, goal.place->z - in_world.z) < kAtFeetMetres) {
        stand();
    }
}

WalkInput WalkTo::update(const PlayerStance& in_world, std::span<const AvatarPose> people,
                         float seconds) {
    if (!goal_) {
        return {};
    }
    head_yaw_ = in_world.yaw;
    if (state_ == State::Going) {
        look_for_goal(in_world, people);
    }
    const auto way = steered(seconds);
    const auto share = pace();
    is_walking_ = share > 0.0F;
    auto input = along(way, in_world.yaw, share);
    input.run = run();
    return input;
}

void WalkTo::notice_speed(float metres_per_second, float seconds) {
    constexpr float kHardlyMoving = 0.1F;
    constexpr float kBlockedSeconds = 0.6F;
    const bool is_blocked = is_walking_ && metres_per_second < kHardlyMoving;
    blocked_seconds_ = is_blocked ? blocked_seconds_ + seconds : 0.0F;
    if (blocked_seconds_ >= kBlockedSeconds && goal_) {
        stand();
    }
}

std::optional<WalkGoal::Place> WalkTo::destination() const {
    return goal_ && state_ == State::Going ? goal_->place : std::nullopt;
}

void WalkTo::look_for_goal(const PlayerStance& in_world, std::span<const AvatarPose> people) {
    // Close by, the way there turns with every step.
    constexpr float kTooNear = 0.5F;
    if (goal_->player != PlayerId{}) {
        const auto person = std::ranges::find(people, goal_->player, &AvatarPose::player);
        if (person == people.end()) {
            stand();
            return;
        }
        goal_->place = {person->offset.x(), person->offset.z()};
    }
    const auto x = goal_->place->x - in_world.x;
    const auto z = goal_->place->z - in_world.z;
    metres_left_ = std::hypot(x, z);
    if (metres_left_ > kTooNear) {
        goal_->yaw = yaw_towards(x, z);
    }
}

void WalkTo::stand() {
    state_ = State::Standing;
    goal_->yaw = head_yaw_;
    free_turn_ = kLeastFreeTurn;
    blocked_seconds_ = 0.0F;
}

float WalkTo::steered(float seconds) {
    constexpr float kTakeOverSeconds = 0.7F;
    auto& way = goal_->yaw;
    if (state_ == State::Steering) {
        free_turn_ *= 1.0F - body::share_of_way(seconds, kTakeOverSeconds);
    } else {
        free_turn_ =
            std::clamp(std::abs(body::shortest_turn(way, head_yaw_)), kLeastFreeTurn, free_turn_);
    }
    const auto off = body::shortest_turn(way, head_yaw_);
    const auto past = std::copysign(std::max(std::abs(off) - free_turn_, 0.0F), off);
    const auto steered = way + past;
    if (std::abs(past) > kLeaveGoal) {
        state_ = State::Steering;
    }
    if (state_ == State::Steering) {
        way = steered;
    }
    return steered;
}

float WalkTo::pace() {
    /// Where walking becomes slower.
    constexpr float kSlowMetres = 1.5F;
    constexpr float kThereMetres = 0.15F;
    if (state_ != State::Going) {
        return state_ == State::Steering ? 1.0F : 0.0F;
    }
    const auto slower = [](float metres) {
        return std::sqrt(std::clamp(metres / kSlowMetres, 0.0F, 1.0F));
    };
    if (goal_->player == PlayerId{}) {
        if (metres_left_ <= kThereMetres) {
            stand();
            return 0.0F;
        }
        return slower(metres_left_ - kThereMetres / 2.0F);
    }
    is_beside_ = metres_left_ <= (is_beside_ ? kGoOnMetres : kBesideMetres);
    return is_beside_ ? 0.0F : slower(metres_left_ - kBesideMetres + 0.1F);
}

float WalkTo::run() const {
    /// A run needs more room to become a walk.
    constexpr float kLastMetres = 3.0F;
    constexpr float kSlowMetres = 4.0F;
    if (!runs_ || state_ == State::Standing) {
        return 0.0F;
    }
    return state_ == State::Steering
               ? 1.0F
               : std::clamp((metres_left_ - kLastMetres) / kSlowMetres, 0.0F, 1.0F);
}

}  // namespace vw::client
