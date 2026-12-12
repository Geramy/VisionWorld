#pragma once

#include <VWClient/Input/HeadTracker.hpp>
#include <VWClient/Render/WorldRenderer.hpp>

namespace vw::client {

/// Follows the system's rhythm: when to start a frame, and when to stop.
class FrameLoop {
public:
    explicit FrameLoop(cp_layer_renderer_t layer);

    /// Returns when the immersive space has closed.
    void run();

private:
    void run_frame();

    cp_layer_renderer_t layer_;
    HeadTracker head_;
    WorldRenderer renderer_;
};

}  // namespace vw::client
