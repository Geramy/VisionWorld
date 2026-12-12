#pragma once

#import <CompositorServices/CompositorServices.h>

namespace vw::client {

/// What the system lets the world do at the moment, in words for the log.
class LayerState {
public:
    static const char* words_for(cp_layer_renderer_state state);
};

}  // namespace vw::client
