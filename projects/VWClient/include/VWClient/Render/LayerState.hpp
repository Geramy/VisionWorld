#pragma once

#import <CompositorServices/CompositorServices.h>

#include <optional>

namespace vw::client {

/// What the system lets the world do at the moment. Logs each change once.
class LayerState {
public:
    void note(cp_layer_renderer_state state, bool has_head);

private:
    static const char* words_for(cp_layer_renderer_state state);

    std::optional<cp_layer_renderer_state> state_;
    bool has_head_ = false;
};

}  // namespace vw::client
