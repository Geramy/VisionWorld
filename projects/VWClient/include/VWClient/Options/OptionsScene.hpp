#pragma once

#include <VWClient/Land/WorldGround.hpp>
#include <VWClientCore/Loose/ShownThing.hpp>
#include <VWClientCore/Movement/RoomPlacement.hpp>
#include <VWClientCore/Options/BoardFit.hpp>
#include <VWClientCore/Things/ThingsMoment.hpp>
#include <VWClientCore/View/HeadPose.hpp>
#include <VWClientCore/View/RoundTarget.hpp>
#include <VWClientCore/World/AvatarPose.hpp>
#include <VWClientCore/World/Scene.hpp>
#include <VWLoose/Things/ModelMeshBank.hpp>

#include <optional>
#include <span>

namespace vw::client {

/// Where the player is, and what is around them.
struct OptionsScene {
    RoomPlacement room;
    HeadPose head;
    wire::WorldPosition here;
    std::span<const AvatarPose> people;
    const WorldGround& ground;
    Scene scene;
    /// What hangs in front of them, which the options leave free.
    std::optional<RoundTarget> small_map;
    std::span<const std::optional<RoundTarget>> buttons;
    BoardFit fit{};
    /// What people built. May be null.
    const ThingsMoment* things = nullptr;
    /// Physically simulated loose things around the player.
    std::span<const ShownThing> loose{};
    /// Decoded triangle mesh BVHs for imported models. May be null.
    const loose::ModelMeshBank* meshes = nullptr;
};

}  // namespace vw::client
