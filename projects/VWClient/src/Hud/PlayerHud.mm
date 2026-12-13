#include <VWClient/Hud/PlayerHud.hpp>

#include <VWClient/App/WatchedSetting.hpp>

#include <VWClientCore/Movement/Heading.hpp>

#import <Foundation/Foundation.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace vw::client {
namespace {

NSString* const kSetting = @"ShowHud";
/// In degrees. The menu's settings change it.
NSString* const kSide = @"HudSide";
NSString* const kAtSides = @"ButtonsAtSides";
NSString* const kHide = @"HideButtons";

bool is_on(NSString* setting) {
    return [NSUserDefaults.standardUserDefaults boolForKey:setting];
}

HeadPose pose_of(const simd_float4x4& from_head) {
    const auto place = from_head.columns[3];
    const auto up = from_head.columns[1];
    const auto forward = -from_head.columns[2];
    return {place.x, place.y, place.z,
            Heading::of({forward.x, forward.y, forward.z}, {up.x, up.y, up.z}),
            std::asin(std::clamp(forward.y, -1.0F, 1.0F))};
}

}  // namespace

PlayerHud::PlayerHud() {
    [NSUserDefaults.standardUserDefaults registerDefaults:@{
        kSetting : @YES,
        kAtSides : @NO,
        kHide : @YES,
        kSide : @(std::round(HudFrame::kUsualSide / HudSpots::kDegree))
    }];
}

void PlayerHud::fit(std::span<const EyeWindow> eyes) {
    const auto side =
        WatchedSetting::now<[] { return [NSUserDefaults.standardUserDefaults floatForKey:kSide]; }>() * HudSpots::kDegree;
    const bool is_at_sides = WatchedSetting::now<[] { return is_on(kAtSides); }>();
    if (side == wished_side_ && is_at_sides == is_at_sides_ && std::ranges::equal(eyes, eyes_)) {
        return;
    }
    wished_side_ = side;
    is_at_sides_ = is_at_sides;
    eyes_.assign(eyes.begin(), eyes.end());
    frame_ = HudFrame::within(eyes, side);
    board_.lay_out(is_at_sides ? HudLayout{} : HudLayout::with_row(frame_.side), frame_);
}

void PlayerHud::begin_frame(const simd_float4x4& room_from_head, double shown_at) {
    constexpr double kLongestFrame = 0.1;
    const auto passed = shown_at - std::exchange(shown_at_, shown_at);
    seconds_ = static_cast<float>(std::clamp(passed, 0.0, kLongestFrame));
    room_from_head_ = room_from_head;
    board_.show(WatchedSetting::now<[] { return is_on(kSetting); }>());
    head_ = pose_of(room_from_head);
    follow_.update(head_, seconds_);
    const auto way = follow_.way();
    wake_.update(std::exchange(is_used_, false) || board_.wakes_row(), seconds_);
    const auto& layout = board_.layout();
    const bool may_rest = layout.row && !layout.is_flat && WatchedSetting::now<[] { return is_on(kHide); }>();
    awake_ = may_rest ? wake_.amount() : 1.0F;
    const simd_float3x3 room_from_view{room_from_head.columns[0].xyz, room_from_head.columns[1].xyz,
                                       room_from_head.columns[2].xyz};
    view_from_follow_ = simd_mul(simd_transpose(room_from_view),
                                 simd_matrix3x3(simd_mul(simd_quaternion(way.yaw, simd_float3{0, 1, 0}),
                                                         simd_quaternion(way.pitch, simd_float3{1, 0, 0}))));
}

std::optional<ViewPlace> PlayerHud::place_of(std::string_view name, HudOwner owner) const {
    const auto place = board_.place_of(name, owner);
    if (!place) {
        return std::nullopt;
    }
    if (board_.layout().is_flat) {
        return ViewPlace::flat(place->yaw, place->pitch, place->metres);
    }
    const auto at = ViewPlace::at(place->yaw, place->pitch, place->metres);
    return place->follows ? at.turned(view_from_follow_) : at;
}

std::optional<RoundTarget> PlayerHud::target_of(std::string_view name, float radius,
                                                HudOwner owner) const {
    const auto place = place_of(name, owner);
    if (!place) {
        return std::nullopt;
    }
    const auto in_room = [&](simd_float3 v, float w) {
        const auto moved = simd_mul(room_from_head_, simd_make_float4(v, w));
        return wire::Vec3{moved.x, moved.y, moved.z};
    };
    return RoundTarget{in_room(place->centre, 1), in_room(place->right * radius, 0),
                       in_room(place->up * radius, 0)};
}

BoardFit PlayerHud::board_fit() const {
    const auto& layout = board_.layout();
    return layout.is_flat ? BoardFit{layout.option_radians_per_point, BoardFit::Screen{head_, frame_}}
                          : BoardFit{};
}

simd_float3 PlayerHud::in_view(const wire::Vec3& direction) const {
    const simd_float4 in_room{direction.x(), direction.y(), direction.z(), 0};
    return simd_mul(simd_transpose(room_from_head_), in_room).xyz;
}

}  // namespace vw::client
