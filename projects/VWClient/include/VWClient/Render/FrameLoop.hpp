#pragma once

#include <VWClient/Debug/FrameMeter.hpp>
#include <VWClient/Debug/MotionLog.hpp>
#include <VWClient/Debug/PinchLog.hpp>
#include <VWClient/Debug/Scripts.hpp>
#include <VWClient/Debug/SmoothnessLog.hpp>
#include <VWClient/Input/EyeLeveling.hpp>
#include <VWClient/Input/HeadTracker.hpp>
#include <VWClient/Input/PlayerControls.hpp>
#include <VWClient/Land/LandLoader.hpp>
#include <VWClient/Land/WorldGround.hpp>
#include <VWClient/Map/MapDesk.hpp>
#include <VWClient/Menu/SideMenu.hpp>
#include <VWClient/Net/WorldConnection.hpp>
#include <VWClient/Options/OptionsDesk.hpp>
#include <VWClient/Render/WorldRenderer.hpp>
#include <VWClient/Weather/CloudView.hpp>
#include <VWClientCore/Look/Showroom.hpp>
#include <VWClientCore/Movement/Walker.hpp>
#include <VWClientCore/View/EdgeFade.hpp>
#include <VWClientCore/World/AvatarMotion.hpp>
#include <VWClientCore/World/Whereabouts.hpp>

#include <optional>

namespace vw::client {

/// Follows the system's rhythm: when to start a frame, and when to stop.
class FrameLoop {
public:
    /// All of them must outlive the loop.
    FrameLoop(cp_layer_renderer_t layer, HandReader& hands, EyeLevel& eye_level,
              WorldConnection& connection, SignNews& sign, const MenuLink& menu,
              OptionsLink& options);

    /// Returns when the immersive space has closed. False when that was before
    /// anything was drawn.
    bool run();

private:
    void log_changes();
    void run_frame();
    /// False when the system cancelled the frame, as it does when the world closes.
    bool draw(cp_frame_t frame);
    /// Moves everything on to the moment when the frame is seen.
    void move_world(cp_frame_timing_t timing);
    void change_land();
    void travel(float seconds);
    void update_maps(float seconds);
    void offer_options(float seconds);
    /// Where the player is in the world.
    [[nodiscard]] wire::WorldPosition here() const;
    /// Where the player's room is seen to stand.
    [[nodiscard]] RoomPlacement seen_room() const;
    void move_player(float seconds);
    void move_others(float seconds);

    cp_layer_renderer_t layer_;
    std::optional<cp_layer_renderer_state> logged_state_;
    bool has_drawn_ = false;
    bool has_found_head_ = false;
    HeadTracker head_;
    WorldRenderer renderer_;
    FrameMeter meter_;
    SmoothnessLog smoothness_;
    PlayerControls controls_;
    MapDesk maps_;
    EyeLeveling eyes_;
    const MenuLink& menu_;
    SideMenu side_menu_;
    OptionsDesk options_;
    Scripts scripts_;
    MotionLog motion_;
    PinchLog pinch_log_;
    WorldGround ground_;
    Walker<WorldGround> walker_{ground_};
    EdgeFade edges_;
    WorldConnection& connection_;
    LandLoader land_;
    AvatarMotion others_;
    Showroom showroom_;
    SharedSky sky_{CloudView::weather_now()};
    /// Until a server says otherwise, where players usually start.
    Whereabouts whereabouts_{wire::WorldPosition{0, 0, wire::Vec3{512.0F, 0.0F, 512.0F}}};
    /// When the last frame reached the player's eyes, in seconds.
    CFTimeInterval shown_at_ = 0;
};

}  // namespace vw::client
