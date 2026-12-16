#pragma once

#include <VWClient/Hud/HoldRingPass.hpp>
#include <VWClient/Hud/HudClock.hpp>
#include <VWClient/Hud/MicrophonePass.hpp>
#include <VWClient/Hud/PlayerHud.hpp>
#include <VWClient/Hud/SideButtonsPass.hpp>
#include <VWClient/Hud/SignPass.hpp>
#include <VWClient/Map/LargeMapPass.hpp>
#include <VWClient/Map/MapPass.hpp>
#include <VWClient/Options/OptionsPass.hpp>
#include <VWClient/Render/EdgeShadePass.hpp>
#include <VWClient/Render/EyePicture.hpp>
#include <VWClient/Render/LoomPresenter.hpp>
#include <VWClient/Render/MetalRtPresenter.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/FrameMemory.hpp>
#include <VWClient/Render/ScenePasses.hpp>
#include <VWClient/Render/WorldMoment.hpp>
#include <VWClient/Waypoints/WaypointPass.hpp>

#include <chrono>
#include <optional>
#include <span>
#include <vector>

namespace vw::client {

/// Draws everything that a player sees, on whatever device shows it.
class WorldPasses {
public:
    /// `sign` and `options` must outlive this.
    WorldPasses(const PipelineFactory& factory, id<MTLDevice> device, SignNews& sign,
                OptionsLink& options);

    /// Waits until there is memory for one more frame. Call it before looking where the head
    /// is, which should be as late as possible.
    void begin_frame(id<MTLCommandBuffer> commands) { memory_.begin_frame(commands); }
    void draw(id<MTLCommandBuffer> commands, const EyePicture& picture,
              const simd_float4x4& room_from_head, const WorldMoment& moment);

    /// For those who know what the player's device shows of it.
    [[nodiscard]] PlayerHud& hud() { return hud_; }

    /// The small map in the player's room, as last drawn.
    [[nodiscard]] std::optional<RoundTarget> small_map() const { return map_.target(hud_); }
    /// The same for the buttons, of which the microphone's is the last.
    [[nodiscard]] std::span<const ButtonGroup::Place> side_buttons() const {
        return button_places_;
    }
    [[nodiscard]] const HeadPose& head() const { return hud_.head(); }
    [[nodiscard]] BoardFit board_fit() const { return hud_.board_fit(); }
    [[nodiscard]] const OptionsPass& options() const { return options_; }
    [[nodiscard]] PeopleNotes people() const { return scene_.avatars().notes(); }

private:
    [[nodiscard]] VWSceneUniforms make_uniforms(const EyePicture& picture,
                                                const simd_float4x4& world_from_head,
                                                const WorldMoment& moment) const;
    void prepare_hud(id<MTLCommandBuffer> commands, const MapMoment& moment, double shown_at);
    void encode_hud(id<MTLRenderCommandEncoder> encoder, const EyePicture& picture,
                    const simd_float4x4& room_from_head, const WorldMoment& moment);
    /// Names fade behind the map and the buttons.
    void cover_plates(const simd_float4x4& world_from_room);

    FrameMemory memory_;
    GroundTextures ground_textures_;
    ScenePasses scene_;
    LoomPresenter loom_;
    MetalRtPresenter metal_rt_;
    WaypointPass waypoints_;
    PlateCover plate_cover_;
    EdgeShadePass edge_shade_;
    PlayerHud hud_;
    MapPass map_;
    LargeMapPass large_map_;
    SignPass sign_;
    HudClock clock_;
    SignPass clock_sign_;
    HoldRingPass hold_ring_;
    SideButtonsPass side_buttons_;
    MicrophonePass microphone_;
    std::vector<ButtonGroup::Place> button_places_;
    OptionsPass options_;
    std::chrono::steady_clock::time_point started_at_ = std::chrono::steady_clock::now();
};

}  // namespace vw::client
