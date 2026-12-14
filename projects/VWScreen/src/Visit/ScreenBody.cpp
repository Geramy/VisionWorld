#include <VWScreen/Visit/ScreenBody.hpp>

#include <VWClient/Comfort/ComfortSettings.hpp>
#include <VWClient/Input/StickReader.hpp>
#include <VWClientCore/Jump/NeckHeight.hpp>
#include <VWShared/Avatar/Skeleton.hpp>

#include <utility>

namespace vw::client {
namespace {

template <typename... Cases>
struct Match : Cases... {
    using Cases::operator()...;
};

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
    desk_.report(now, [&](const PinchUpdate& pinch) { hands_.pinch(pinch, WalkingWith::None); });
    stance_->yaw = eye_.pose().yaw;
}

void ScreenBody::hear(const ScreenEvent& event, const ScreenThings& things) {
    using On = TouchDesk::On;
    std::visit(Match{[&](const ScreenShape& screen) { eye_.fit(screen); },
                     [&](const StickPlaced& stick) { desk_.place_stick(stick.middle); },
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
    sticks_ = StickReader::read();
    if (!is_paused_) {
        eye_.turn_with_stick(sticks_.right_x, sticks_.right_y, seconds,
                             ComfortSettings::controller_look_speed());
        jumps_ = jumps_ || (sticks_.is_jumping && !was_jumping_);
    }
    was_jumping_ = sticks_.is_jumping;
}

WalkInput ScreenBody::read_steering() {
    const bool jumps = std::exchange(jumps_, false);
    auto input = steering_.read(sticks_, desk_.stick().read(), keys_.read(), is_paused_);
    input.jump.jumps = jumps && !is_paused_;
    return input;
}

void ScreenBody::do_set_paused(bool is_paused) {
    is_paused_ = is_paused;
}

}  // namespace vw::client
