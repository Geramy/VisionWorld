#pragma once

#include <VWClientCore/Movement/HeldPinches.hpp>
#include <VWClientCore/Movement/RoomPlacement.hpp>
#include <VWClientCore/Movement/WalkGoal.hpp>
#include <VWClientCore/Options/HoldMeaning.hpp>
#include <VWClientCore/Options/TargetFinder.hpp>
#include <VWClientCore/World/PlayerStance.hpp>

#include <cmath>
#include <optional>
#include <span>

namespace vw::client {

/// Finds where somebody wants to walk who pinches. All must outlive it.
template <typename Ground>
struct WalkAim {
    /// Where the player's room is seen to stand, and they in the world.
    RoomPlacement room;
    PlayerStance here;
    std::span<const AvatarPose> people;
    const Ground& ground;
    wire::WorldPosition origin;

    /// Empty when the pinch means something else.
    [[nodiscard]] std::optional<WalkGoal> operator()(const Pinch& pinch) const {
        if (!pinch.ray) {
            return WalkGoal{.yaw = here.yaw};
        }
        const Sightline look{*pinch.ray, room};
        const auto target = TargetFinder{ground}.find(look, people, origin);
        const auto goal = WalkGoal::of(target, look, here.yaw, origin);
        const auto metres =
            goal.place ? std::hypot(goal.place->x - here.x, goal.place->z - here.z) : 0.0F;
        const bool is_meant = meaning_of_hold(pinch.use, target, metres) == HoldMeaning::Walk;
        return is_meant ? std::optional{goal} : std::nullopt;
    }
};

}  // namespace vw::client
