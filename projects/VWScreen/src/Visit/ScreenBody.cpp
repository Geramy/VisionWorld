#include <VWScreen/Visit/ScreenBody.hpp>

#include <VWClient/Input/StickReader.hpp>
#include <VWClientCore/Jump/NeckHeight.hpp>
#include <VWShared/Avatar/Skeleton.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <span>
#include <utility>

namespace vw::client {
namespace {

template <typename... Cases>
struct Match : Cases... {
    using Cases::operator()...;
};

/// The one that pushes furthest.
WalkInput strongest(std::span<const WalkInput> inputs) {
    return *std::ranges::max_element(inputs, {}, [](const WalkInput& input) {
        return std::hypot(input.right, input.forward);
    });
}

}  // namespace

ScreenBody::ScreenBody(HandReader& hands)
    : hands_(hands),
      eye_(avatar::Skeleton::kEyeHeightMetres),
      neck_height_(avatar::Skeleton::kEyeHeightMetres - NeckHeight::kUpMetres) {}

void ScreenBody::hear(std::vector<ScreenEvent> events, const ScreenThings& things, double now,
                      float seconds) {
    for (const auto& event : events) {
        hear(event, things);
    }
    read_sticks(seconds);
    desk_.report(now, [&](const PinchUpdate& pinch) { hands_.pinch(pinch); });
    stance_->yaw = eye_.pose().yaw;
}

void ScreenBody::hear(const ScreenEvent& event, const ScreenThings& things) {
    using On = TouchDesk::On;
    std::visit(Match{[&](const ScreenShape& screen) { eye_.fit(screen); },
                     [&](const FingerDown& down) {
                         const bool is_on_thing = things.is_at(eye_.through(down.spot));
                         const auto on = is_on_thing             ? On::Thing
                                         : down.asks_for_options ? On::ViewForOptions
                                                                 : On::View;
                         desk_.begin(down.finger, down.spot, on);
                     },
                     [&](const FingerMoved& moved) { desk_.move(moved.finger, moved.spot); },
                     [&](const FingerUp& up) { desk_.end(up.finger); },
                     [&](const ViewTurned& turned) { eye_.drag(turned.right, turned.down); },
                     [&](const KeyChanged& change) { keys_.set(change.key, change.is_down); },
                     [&](const KeysReleased&) { keys_.release_all(); },
                     [&](const JumpPressed&) { jumps_ = !is_paused_; }},
               event);
}

void ScreenBody::read_sticks(float seconds) {
    // A view that a screen shows may turn evenly. It makes nobody feel sick.
    constexpr float kPointsPerSecond = 900.0F;
    auto sticks = StickReader::read();
    const auto turn = [&](float push) {
        return std::abs(push) > StickControls::kStill ? -push * kPointsPerSecond * seconds : 0.0F;
    };
    if (!is_paused_) {
        eye_.drag(turn(sticks.right_x), -turn(sticks.right_y));
        jumps_ = jumps_ || (sticks.is_jumping && !was_jumping_);
    }
    was_jumping_ = sticks.is_jumping;
    sticks.right_x = 0.0F;
    steered_ = controller_.read(sticks);
}

WalkInput ScreenBody::do_read(const PlayerStance& /*stance*/, float /*seconds*/) {
    const auto& held = hands_.held();
    hand_ = held.other ? held.other : held.walking;
    const bool jumps = std::exchange(jumps_, false);
    if (is_paused_) {
        hand_.reset();
        is_walking_ = false;
        return {};
    }
    auto input = strongest(std::array{desk_.stick().read(), keys_.read(), steered_});
    input.jump.jumps = jumps;
    is_walking_ = input.right != 0.0F || input.forward != 0.0F;
    return input;
}

void ScreenBody::do_set_paused(bool is_paused) {
    is_paused_ = is_paused;
}

}  // namespace vw::client
