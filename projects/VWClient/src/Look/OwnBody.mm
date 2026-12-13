#include <VWClient/Look/OwnBody.hpp>

#include <VWClient/Look/SavedLook.hpp>

#import <Foundation/Foundation.h>

#include <TargetConditionals.h>

#include <memory>
#include <utility>

namespace vw::client {
namespace {

NSString* const kWanted = @"OwnArms";

/// "-ActHands 0" does everything in turn in the simulator, and 1 to 5 one thing; see ActedBody.
std::optional<ActedBody> acted() {
    NSString* const name = @"ActHands";
    NSUserDefaults* options = NSUserDefaults.standardUserDefaults;
    if (!TARGET_OS_SIMULATOR || [options objectForKey:name] == nil) {
        return std::nullopt;
    }
    const auto act = static_cast<std::size_t>([options integerForKey:name]);
    return act == 0 || act >= ActedBody::kActs ? ActedBody{0} : ActedBody{0, static_cast<ActedBody::Act>(act)};
}

BodyUnderHead::Head head_of(const simd_float4x4& room_from_head) {
    const auto& eyes = room_from_head.columns[3];
    const auto turn = simd_quaternion(room_from_head).vector;
    return {.eyes = {eyes.x, eyes.y, eyes.z}, .turn = {turn.x, turn.y, turn.z, turn.w}};
}

}  // namespace

OwnBody::OwnBody(HandTracker& hands, DressingRoom& room)
    : hands_(hands), room_(room), acted_(acted()), look_(SavedLook::read().look) {}

bool OwnBody::is_wanted() {
    [NSUserDefaults.standardUserDefaults registerDefaults:@{kWanted : @YES}];
    return [NSUserDefaults.standardUserDefaults boolForKey:kWanted];
}

void OwnBody::advance(const std::optional<float>& walks_towards, float usual_eyes, float seconds) {
    walks_towards_ = walks_towards;
    usual_eyes_ = usual_eyes;
    // Some frames are never drawn.
    seconds_ += seconds;
    if (is_wanted()) {
        hands_.start();
    }
    choose_look();
}

void OwnBody::choose_look() {
    const auto shown = room_.look();
    if (shown != nullptr) {
        look_ = shown;
    } else if (is_dressing_) {
        look_ = SavedLook::read().look;
    }
    is_dressing_ = shown != nullptr;
}

std::optional<OwnFigure> OwnBody::figure(const simd_float4x4& room_from_head, double shown_at,
                                         const RoomPlacement& room) {
    const auto seconds = std::exchange(seconds_, 0.0F);
    const auto people = room_.people();
    if (!is_wanted() || !(hands_.is_running() || acted_) || people == nullptr || people->empty()) {
        room_.wear_hands(false);
        return std::nullopt;
    }
    const auto head = head_of(room_from_head);
    const auto hands = hands_.at(shown_at);
    real_.advance(head, hands, seconds);
    room_.wear_hands(!real_.are_missed());
    body_.advance({.head = head,
                   .usual_eyes = usual_eyes_,
                   .walks_towards = walks_towards_ ? std::optional{*walks_towards_ - room.yaw()} : std::nullopt,
                   .seconds = seconds});
    auto body = body_.body(head, hands, 0.0F);
    if (acted_) {
        acted_->advance(seconds);
        const auto made_up = acted_->body(0.0F);
        body.left = made_up.left;
        body.right = made_up.right;
    }
    const auto at = room.to_world(body_.stance());
    body.yaw = at.yaw;
    return OwnFigure{.pose = {.player = player_, .offset = {at.x, room.height(), at.z}, .yaw = at.yaw},
                     .look = look_,
                     .body = body};
}

}  // namespace vw::client
