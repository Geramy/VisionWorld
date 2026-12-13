#include <VWClientCore/Movement/HeldWalk.hpp>

#include <algorithm>
#include <utility>

namespace vw::client {

void HeldWalk::press(const Pinch& pinch, const std::optional<WalkGoal>& goal,
                     const PlayerStance& in_world) {
    const bool follows_tap = std::exchange(was_tap_, false) && released_seconds_ <= kAgainSeconds;
    was_standing_ = !walk_.is_on();
    runs_ = may_run_ && (walk_.runs() || follows_tap);
    pinch_ = pinch.number;
    held_seconds_ = 0.0F;
    waiting_ = goal;
    if (walk_.is_on()) {
        // They walk already, so there is nothing to start by accident.
        start_seconds_ = 0.0F;
    } else {
        start_seconds_ = pinch.use == PinchUse::Either ? kEitherStartSeconds : kStartSeconds;
        walked_seconds_ = 0.0F;
    }
    if (!goal) {
        walk_.forget();
    } else if (start_seconds_ == 0.0F) {
        walk_.begin(*std::exchange(waiting_, std::nullopt), in_world, runs_);
    }
}

void HeldWalk::let_go() {
    was_tap_ = was_standing_ && held_seconds_ <= kTapSeconds;
    pinch_ = 0;
    waiting_.reset();
    released_seconds_ = 0.0F;
}

void HeldWalk::give_way() {
    waiting_.reset();
    walk_.forget();
    was_tap_ = false;
}

WalkInput HeldWalk::walk(const PlayerStance& in_world, std::span<const AvatarPose> people,
                         float seconds) {
    const bool is_held = pinch_ != 0;
    (is_held ? held_seconds_ : released_seconds_) += seconds;
    if (waiting_ && held_seconds_ >= start_seconds_) {
        walk_.begin(*std::exchange(waiting_, std::nullopt), in_world, runs_);
    }
    auto input = walk_.update(in_world, people, seconds);
    if (is_held) {
        walked_seconds_ += walk_.is_on() ? seconds : 0.0F;
        return input;
    }
    const auto left = coasting();
    if (left <= 0.0F) {
        walk_.forget();
    }
    input.right *= left;
    input.forward *= left;
    input.run *= left;
    return input;
}

float HeldWalk::coasting() const {
    /// Who let go sooner was not at full speed yet.
    constexpr float kFullSeconds = 0.7F;
    const auto left = std::clamp((kStopSeconds - released_seconds_) / (kStopSeconds - kCoastSeconds),
                                 0.0F, 1.0F);
    return std::min(walked_seconds_ / kFullSeconds, 1.0F) * left * left * (3.0F - 2.0F * left);
}

}  // namespace vw::client
