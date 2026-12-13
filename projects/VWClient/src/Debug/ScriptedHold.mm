#include <VWClient/Debug/ScriptedHold.hpp>

#import <Foundation/Foundation.h>
#include <simd/simd.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace vw::client {
namespace {

float radians_of(NSString* setting) {
    return [NSUserDefaults.standardUserDefaults floatForKey:setting] * std::numbers::pi_v<float> /
           180.0F;
}

Ray look_along(const HeadPose& head, float yaw, float down) {
    return {{head.x, head.y, head.z},
            {-std::sin(yaw) * std::cos(down), -std::sin(down), -std::cos(yaw) * std::cos(down)}};
}

/// At the nearest person in front, but nobody who all but touches the player.
std::optional<Ray> look_at_person(const HeadPose& head, std::span<const AvatarPose> people,
                                  const RoomPlacement& room) {
    constexpr float kNearestMetres = 1.0F;
    constexpr float kWidestAngle = 0.45F;
    constexpr float kChestMetres = 1.2F;
    const auto here = room.to_world({.x = head.x, .z = head.z, .yaw = head.yaw});
    std::optional<Ray> look;
    auto nearest = std::numeric_limits<float>::max();
    for (const auto& person : people) {
        const auto x = person.offset.x() - here.x;
        const auto z = person.offset.z() - here.z;
        const auto metres = std::hypot(x, z);
        const auto aside = std::remainder(std::atan2(-x, -z) - here.yaw, 2 * std::numbers::pi_v<float>);
        if (metres > kNearestMetres && metres < nearest && std::abs(aside) < kWidestAngle) {
            nearest = metres;
            const auto down = head.y + room.height() - person.offset.y() - kChestMetres;
            look = look_along(head, head.yaw + aside, std::atan2(down, metres));
        }
    }
    return look;
}

Ray look_at(const HeadPose& head, const wire::Vec3& place) {
    const auto way =
        simd_normalize(simd_float3{place.x() - head.x, place.y() - head.y, place.z() - head.z});
    return {{head.x, head.y, head.z}, {way.x, way.y, way.z}};
}

/// Counted from 1.
std::vector<std::ptrdiff_t> chosen_rows() {
    NSString* setting = [NSUserDefaults.standardUserDefaults stringForKey:@"ScriptedHoldRow"];
    std::vector<std::ptrdiff_t> rows;
    for (NSString* row in [setting ? setting : @"1" componentsSeparatedByString:@" "]) {
        rows.push_back(row.integerValue);
    }
    return rows;
}

std::optional<simd_float3> drag_set() {
    NSString* setting = [NSUserDefaults.standardUserDefaults stringForKey:@"ScriptedHoldDrag"];
    NSArray<NSString*>* metres = [setting componentsSeparatedByString:@" "];
    if (metres.count != 3) {
        return std::nullopt;
    }
    return simd_float3{metres[0].floatValue, metres[1].floatValue, metres[2].floatValue};
}

float number_of(NSString* setting, float otherwise) {
    const auto number = [NSUserDefaults.standardUserDefaults floatForKey:setting];
    return number > 0.0F ? number : otherwise;
}

PinchUse use_set() {
    NSString* hand = [NSUserDefaults.standardUserDefaults stringForKey:@"ScriptedHoldHand"];
    return [hand isEqualToString:@"left"]     ? PinchUse::Moves
           : [hand isEqualToString:@"either"] ? PinchUse::Either
                                              : PinchUse::Clicks;
}

}  // namespace

ScriptedHold::ScriptedHold(HandReader& hands)
    : hands_(hands),
      every_seconds_([NSUserDefaults.standardUserDefaults floatForKey:@"ScriptedHold"]),
      hold_seconds_(number_of(@"ScriptedHoldSeconds", 0.8F)),
      use_(use_set()),
      walks_too_([NSUserDefaults.standardUserDefaults boolForKey:@"ScriptedHoldWalking"]),
      left_(radians_of(@"ScriptedHoldLeft")),
      down_(radians_of(@"ScriptedHoldDown")),
      chosen_rows_(chosen_rows()),
      drag_(drag_set()),
      is_for_people_([NSUserDefaults.standardUserDefaults boolForKey:@"ScriptedHoldPerson"]) {}

void ScriptedHold::advance(float seconds, const HeadPose& head,
                           const std::optional<OptionsMoment>& options,
                           std::span<const AvatarPose> people, const RoomPlacement& room) {
    constexpr float kQuickSeconds = 0.2F;
    constexpr float kBetweenRows = 1.5F;
    constexpr float kDragSeconds = 1.0F;
    constexpr std::uint32_t kMostPinches = 10;
    if (every_seconds_ <= 0.0F) {
        return;
    }
    now_ += seconds;
    if (now_ >= every_seconds_) {
        now_ = 0.0F;
        ++round_;
    }
    const auto number = round_ * kMostPinches + 1;
    const auto choosing = std::max(now_ - every_seconds_ / 2, 0.0F);
    const auto choice = std::min(static_cast<std::size_t>(choosing / kBetweenRows), chosen_rows_.size() - 1);
    const auto chosen = now_ - every_seconds_ / 2 - static_cast<float>(choice) * kBetweenRows;
    HeldPinches held;
    if (walks_too_ && round_ > 0) {
        held.walking = Pinch{.number = number - 1,
                             .x = -0.3F,
                             .y = 1.0F,
                             .z = -0.3F,
                             .ray = look_along(head, head.yaw, 0.0F),
                             .use = PinchUse::Moves};
    }
    const auto pinch = [&](std::uint32_t count, const Ray& ray) {
        held.other = Pinch{.number = count, .x = 0.3F, .y = 1.0F, .z = -0.3F, .ray = ray, .use = use_};
    };
    if (options) {
        const auto last = static_cast<std::ptrdiff_t>(options->board.rows()) - 1;
        const auto row = std::clamp(chosen_rows_[choice] - 1, std::ptrdiff_t{0}, last);
        row_ = look_at(head, options->board.row(static_cast<std::size_t>(row)).centre);
    }
    const auto look =
        is_for_people_ ? look_at_person(head, people, room) : look_along(head, head.yaw + left_, down_);
    if (look && round_ > 0 && now_ < hold_seconds_) {
        pinch(number, *look);
    } else if (round_ > 0 && row_ && chosen >= 0.0F && chosen < kQuickSeconds) {
        pinch(number + 1 + static_cast<std::uint32_t>(choice), *row_);
    }
    const auto dragging = choosing - static_cast<float>(chosen_rows_.size()) * kBetweenRows;
    if (drag_ && look && round_ > 0 && dragging >= 0.0F) {
        if (dragging < kDragSeconds) {
            pinch(number + kMostPinches - 2, *look);
            const auto way = *drag_ * (dragging / kDragSeconds);
            held.other->x += way.x;
            held.other->y += way.y;
            held.other->z += way.z;
        } else if (dragging >= kBetweenRows && dragging < kBetweenRows + kQuickSeconds) {
            pinch(number + kMostPinches - 1, *look);
        }
    }
    hands_.pretend(held);
}

}  // namespace vw::client
