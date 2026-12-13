#pragma once

#include <VWClientCore/Movement/HeldPinches.hpp>
#include <VWClientCore/Movement/RoomPlacement.hpp>
#include <VWClientCore/Movement/WalkGoal.hpp>
#include <VWClientCore/Movement/WalkTo.hpp>
#include <VWClientCore/Options/HoldMeaning.hpp>
#include <VWClientCore/Options/TargetFinder.hpp>
#include <VWClientCore/World/PlayerStance.hpp>
#include <VWClientCore/World/Scene.hpp>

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
    Scene scene;

    /// Empty when the pinch means something else.
    [[nodiscard]] std::optional<WalkGoal> operator()(const Pinch& pinch) const {
        if (!pinch.ray) {
            return WalkGoal{.yaw = here.yaw};
        }
        const Sightline look{*pinch.ray, room};
        const auto target = TargetFinder{ground}.find(look, people, scene);
        auto goal = WalkGoal::of(target, look, here.yaw, scene);
        const auto metres =
            goal.place ? std::hypot(goal.place->x - here.x, goal.place->z - here.z) : 0.0F;
        const bool is_meant = meaning_of_hold(pinch.use, target, metres) == HoldMeaning::Walk;
        if (goal.player != PlayerId{} && metres < WalkTo::kGoOnMetres) {
            // They are with them already. In a crowd nobody could leave otherwise.
            goal = {.yaw = goal.yaw};
        }
        return is_meant ? std::optional{goal} : std::nullopt;
    }
};

}  // namespace vw::client
