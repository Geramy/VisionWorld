#pragma once

#include <VWClient/Land/WorldGround.hpp>
#include <VWClient/Map/LargeMapMoment.hpp>
#include <VWClient/Menu/ButtonLook.hpp>
#include <VWClient/Menu/HoldRing.hpp>
#include <VWClient/Models/ImportedModels.hpp>
#include <VWClient/Models/ImportedSkins.hpp>
#include <VWClient/Options/OptionsMoment.hpp>
#include <VWClient/Render/FrameParts.hpp>
#include <VWClient/Render/ShaderTypes.h>
#include <VWClient/Voice/MicrophoneLook.hpp>
#include <VWClient/Waypoints/ShownWaypoint.hpp>
#include <VWClientCore/Import/PreviewDesk.hpp>
#include <VWClientCore/Loose/ShownThing.hpp>
#include <VWClientCore/Look/OwnFigure.hpp>
#include <VWClientCore/Look/ShownFigure.hpp>
#include <VWClientCore/Movement/RoomPlacement.hpp>
#include <VWClientCore/Movement/ThingsInTheWay.hpp>
#include <VWClientCore/Speech/SpeechBoard.hpp>
#include <VWClientCore/Things/ThingAnimBook.hpp>
#include <VWClientCore/Things/ThingsMoment.hpp>
#include <VWClientCore/World/AvatarPose.hpp>
#include <VWClientCore/World/Scene.hpp>
#include <VWLoose/Things/ModelMeshBank.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <optional>
#include <span>

namespace vw::client {

/// Everything in the world that differs from one frame to the next.
struct WorldMoment {
    /// Where the player's real room stands.
    RoomPlacement room;
    /// See EdgeFade.
    float edges_darkened;
    std::span<const AvatarPose> others;
    /// What they say.
    SpeechBoard& speech;
    const WorldGround& ground;
    VWClouds clouds;
    /// All places are measured in it.
    Scene scene;
    /// 1 when the player must see nothing.
    float darkness;
    LargeMapMoment large_map;
    HoldRing hold{};
    /// At the side of the view.
    std::span<const ButtonLook> buttons{};
    MicrophoneLook microphone{};
    std::optional<OptionsMoment> options{};
    /// While they change their look.
    std::optional<ShownFigure> own_figure{};
    /// Marks where the player walks to. May be null.
    LandBorders::Steps goal_mark{};
    /// A file that they may import. Nobody else sees it.
    std::optional<PreviewMoment> preview{};
    /// Only where the player sees through the eyes of their avatar.
    std::optional<OwnFigure> own_body{};
    bool sees_own_body = true;
    /// What people built. Null for nothing.
    const ThingsMoment* things = nullptr;
    /// Physically simulated loose things around the player.
    std::span<const ShownThing> loose{};
    /// How imported ones look. Null when they are drawn as boxes.
    ImportedModels* models = nullptr;
    /// Active named-part animations and decoded model meshes for GPU part animation.
    const ThingAnimBook* anims = nullptr;
    const loose::ModelMeshBank* meshes = nullptr;
    double anim_time_sec = 0.0;
    /// What others painted on themselves. May be null.
    std::shared_ptr<ImportedSkins> skins{};
    /// The same for whoever stands on it. Null for nothing.
    const ThingsInTheWay* in_the_way = nullptr;
    /// Signs that point to places, the furthest first.
    std::span<const ShownWaypoint> waypoints{};
    /// What to draw while nothing hides the world.
    FrameParts parts = FrameParts::all();
    /// Drawn with one even color, in a measuring run; see PaintablePipeline.
    FrameParts painted = FrameParts::none();

    [[nodiscard]] bool shows_world() const { return darkness < 1.0F; }
};

}  // namespace vw::client
