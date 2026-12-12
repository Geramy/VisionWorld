#include <VWClient/App/ClientEngine.h>

#include <VWClient/Render/FrameLoop.hpp>

void vw_client_run(cp_layer_renderer_t layer_renderer) {
    vw::client::FrameLoop{layer_renderer}.run();
}
