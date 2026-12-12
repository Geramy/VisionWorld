#include <VWClient/Hud/PlayerHud.hpp>

#include <VWClientCore/Movement/Heading.hpp>

#import <Foundation/Foundation.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace vw::client {
namespace {

NSString* const kSetting = @"ShowHud";

HeadPose pose_of(const simd_float4x4& from_head) {
    const auto place = from_head.columns[3];
    const auto up = from_head.columns[1];
    const auto forward = -from_head.columns[2];
    return {place.x, place.y, place.z,
            Heading::of({forward.x, forward.y, forward.z}, {up.x, up.y, up.z}),
            std::asin(std::clamp(forward.y, -1.0F, 1.0F))};
}

ViewPlace place_in(const simd_float4x4& from_head, const HudPlace& place) {
    return ViewPlace::at(from_head, place.yaw, place.pitch, place.metres);
}

}  // namespace

PlayerHud::PlayerHud() {
    [NSUserDefaults.standardUserDefaults registerDefaults:@{kSetting : @YES}];
}

void PlayerHud::begin_frame(const simd_float4x4& room_from_head,
                            const simd_float4x4& world_from_room, double shown_at) {
    constexpr double kLongestFrame = 0.1;
    const auto passed = shown_at - std::exchange(shown_at_, shown_at);
    seconds_ = static_cast<float>(std::clamp(passed, 0.0, kLongestFrame));
    room_from_head_ = room_from_head;
    world_from_head_ = simd_mul(world_from_room, room_from_head);
    board_.show([NSUserDefaults.standardUserDefaults boolForKey:kSetting]);
    head_ = pose_of(room_from_head);
}

std::optional<ViewPlace> PlayerHud::place_of(std::string_view name, HudOwner owner) const {
    const auto place = board_.place_of(name, owner);
    return place ? std::optional{place_in(world_from_head_, *place)} : std::nullopt;
}

std::optional<RoundTarget> PlayerHud::target_of(std::string_view name, float radius,
                                                HudOwner owner) const {
    const auto place = board_.place_of(name, owner);
    if (!place) {
        return std::nullopt;
    }
    const auto in_room = place_in(room_from_head_, *place);
    const auto plain = [](simd_float3 v) { return wire::Vec3{v.x, v.y, v.z}; };
    return RoundTarget{plain(in_room.centre), plain(in_room.right * radius),
                       plain(in_room.up * radius)};
}

}  // namespace vw::client
