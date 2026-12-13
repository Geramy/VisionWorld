#pragma once

#import <CompositorServices/CompositorServices.h>

#include <VWClientCore/Graphics/GraphicsKind.hpp>

namespace vw::client {

/// Keeps the pictures of a headset as sharp as the player wants them. Until somebody changes
/// that, everything stays with the system.
class LayerSharpness {
public:
    /// Call it before each frame.
    void follow(cp_layer_renderer_t layer);

private:
    GraphicsStep step_ = GraphicsStep::Usual;
};

}  // namespace vw::client
