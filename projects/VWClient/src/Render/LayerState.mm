#include <VWClient/Render/LayerState.hpp>

namespace vw::client {

const char* LayerState::words_for(cp_layer_renderer_state state) {
    switch (state) {
        case cp_layer_renderer_state_paused:
            return "The world is paused";
        case cp_layer_renderer_state_running:
            return "The world is running";
        case cp_layer_renderer_state_invalidated:
            return "The world is closing";
    }
    return "The world is in an unknown state";
}

}  // namespace vw::client
