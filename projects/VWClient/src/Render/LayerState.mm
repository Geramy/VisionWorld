#include <VWClient/Render/LayerState.hpp>

#include <VWClient/Debug/StartupLog.hpp>

namespace vw::client {

void LayerState::note(cp_layer_renderer_state state, bool has_head) {
    if (state_ != state) {
        state_ = state;
        StartupLog::write(words_for(state));
    }
    if (!has_head_ && has_head) {
        has_head_ = true;
        StartupLog::write("Head tracking works");
    }
}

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
