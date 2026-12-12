#pragma once

#include <VWClient/Input/HeadTracker.hpp>
#include <VWClient/Net/WorldConnection.hpp>
#include <VWClient/Render/WorldRenderer.hpp>
#include <VWClientCore/World/AvatarMotion.hpp>

namespace vw::client {

/// Follows the system's rhythm: when to start a frame, and when to stop.
class FrameLoop {
public:
    /// `connection` must outlive the loop.
    FrameLoop(cp_layer_renderer_t layer, WorldConnection& connection);

    /// Returns when the immersive space has closed.
    void run();

private:
    void run_frame();
    void move_others(cp_frame_timing_t timing);

    cp_layer_renderer_t layer_;
    HeadTracker head_;
    WorldRenderer renderer_;
    WorldConnection& connection_;
    AvatarMotion others_;
    /// When the last frame reached the player's eyes, in seconds.
    CFTimeInterval shown_at_ = 0;
};

}  // namespace vw::client
