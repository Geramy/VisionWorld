#pragma once

#include <VWClient/Debug/FrameCapture.hpp>
#include <VWClient/Debug/FrameWatchers.hpp>
#include <VWClient/Hud/HoldRingPass.hpp>
#include <VWClient/Hud/HudClock.hpp>
#include <VWClient/Hud/HudFit.hpp>
#include <VWClient/Hud/PlayerHud.hpp>
#include <VWClient/Hud/SideButtonsPass.hpp>
#include <VWClient/Hud/SignPass.hpp>
#include <VWClient/Input/HeadTracker.hpp>
#include <VWClient/Land/BorderPass.hpp>
#include <VWClient/Map/LargeMapPass.hpp>
#include <VWClient/Map/MapPass.hpp>
#include <VWClient/Options/OptionsPass.hpp>
#include <VWClient/Render/AvatarPass.hpp>
#include <VWClient/Render/CloudPictures.hpp>
#include <VWClient/Render/EdgeShadePass.hpp>
#include <VWClient/Render/GazeAreas.hpp>
#include <VWClient/Render/GroundNoise.hpp>
#include <VWClient/Render/GroundTextures.hpp>
#include <VWClient/Render/FarLandPass.hpp>
#include <VWClient/Render/LandPass.hpp>
#include <VWClient/Render/NamePass.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/SceneUniformRing.hpp>
#include <VWClient/Render/SkyPass.hpp>
#include <VWClient/Render/SpeechPass.hpp>
#include <VWClient/Render/TerrainPass.hpp>
#include <VWClient/Render/ViewBounds.hpp>
#include <VWClient/Render/WaterPass.hpp>
#include <VWClient/Render/WorldMoment.hpp>

#include <chrono>
#include <optional>

namespace vw::client {

/// Draws one picture of the world, for both eyes at once.
class WorldRenderer {
public:
    /// `sign` and `options` must outlive this.
    WorldRenderer(cp_layer_renderer_t layer, id<MTLDevice> device, SignNews& sign,
                  OptionsLink& options);

    void draw(cp_drawable_t drawable, HeadTracker& head, const WorldMoment& moment,
              FrameWatchers& watchers);

    /// The small map in the player's room, as last drawn.
    [[nodiscard]] std::optional<RoundTarget> small_map() const { return map_.target(hud_); }
    /// The same for the buttons at the side.
    [[nodiscard]] std::span<const ButtonGroup::Place> side_buttons() const {
        return side_buttons_.places();
    }
    [[nodiscard]] const HeadPose& head() const { return hud_.head(); }
    [[nodiscard]] PeopleNotes people() const { return avatars_.notes(); }

private:
    [[nodiscard]] VWSceneUniforms make_uniforms(cp_drawable_t drawable,
                                                const simd_float4x4& world_from_head,
                                                const WorldMoment& moment) const;
    /// Everything that the dark of a journey hides.
    void draw_world(id<MTLRenderCommandEncoder> encoder, const WorldMoment& moment,
                    const simd_float4x4& world_from_head, const ViewBounds& bounds);
    /// Names fade behind the map and the buttons.
    void cover_plates(const simd_float4x4& world_from_room);
    /// Tells the headset what can be pinched.
    void draw_gaze_areas(id<MTLCommandBuffer> commands, cp_drawable_t drawable,
                         const WorldMoment& moment, const simd_float4x4& room_from_head);

    id<MTLCommandQueue> queue_;
    PipelineFactory pipelines_;
    SceneUniformRing uniforms_;
    GroundTextures ground_textures_;
    CloudPictures clouds_;
    GroundNoise ground_noise_;
    TerrainPass terrain_;
    LandPass land_;
    FarLandPass far_land_;
    AvatarPass avatars_;
    SkyPass sky_;
    WaterPass water_;
    NamePass names_;
    SpeechPass speech_;
    PlateCover plate_cover_;
    EdgeShadePass edge_shade_;
    PlayerHud hud_;
    HudFit hud_fit_;
    MapPass map_;
    LargeMapPass large_map_;
    SignPass sign_;
    HudClock clock_;
    SignPass clock_sign_;
    HoldRingPass hold_ring_;
    SideButtonsPass side_buttons_;
    BorderPass borders_;
    OptionsPass options_;
    GazeAreas gaze_areas_;
    FrameCapture capture_;
    std::chrono::steady_clock::time_point started_at_ = std::chrono::steady_clock::now();
};

}  // namespace vw::client
