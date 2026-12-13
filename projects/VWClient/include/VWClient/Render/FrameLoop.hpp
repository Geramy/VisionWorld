#pragma once

#include <VWClient/Debug/FrameWatchers.hpp>
#include <VWClient/Debug/MotionLog.hpp>
#include <VWClient/Debug/PinchLog.hpp>
#include <VWClient/Debug/Scripts.hpp>
#include <VWClient/Input/HeadsetBody.hpp>
#include <VWClient/Menu/GrownRowDesk.hpp>
#include <VWClient/Play/WorldPlay.hpp>
#include <VWClient/Render/LayerState.hpp>
#include <VWClient/Render/WorldRenderer.hpp>

namespace vw::client {

/// Follows the system's rhythm: when to start a frame, and when to stop.
class FrameLoop {
public:
    /// All of them must outlive the loop.
    FrameLoop(cp_layer_renderer_t layer, HandReader& hands, EyeLevel& eye_level,
              WorldConnection& connection, const nature::LandGenerator& land, SignNews& sign,
              const MenuLink& menu, OptionsLink& options);

    /// Returns when the immersive space has closed. False when that was before
    /// anything was drawn.
    bool run();

private:
    void run_frame();
    /// False when the system cancelled the frame, as it does when the world closes.
    bool draw(cp_frame_t frame);
    /// Moves everything on to the moment when the frame is seen.
    void move_world(cp_frame_timing_t timing);

    cp_layer_renderer_t layer_;
    LayerState state_;
    bool has_drawn_ = false;
    HeadsetBody body_;
    WorldRenderer renderer_;
    WorldPlay<HeadsetBody> play_;
    OwnBody own_body_;
    Scripts scripts_;
    FrameWatchers watchers_;
    GrownRowDesk grown_row_;
    MotionLog motion_;
    PinchLog pinch_log_;
    /// When the last frame reached the player's eyes, in seconds.
    CFTimeInterval shown_at_ = 0;
};

}  // namespace vw::client
