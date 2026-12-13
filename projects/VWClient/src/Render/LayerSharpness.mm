#include <VWClient/Render/LayerSharpness.hpp>

#include <VWClient/Graphics/GraphicsSettings.hpp>
#include <VWClient/Graphics/LayerQuality.hpp>

#include <algorithm>
#include <utility>

namespace vw::client {

void LayerSharpness::follow(cp_layer_renderer_t layer) {
    const auto step = GraphicsSettings::now().step(GraphicsKind::Sharpness);
    if (std::exchange(step_, step) == step) {
        return;
    }
    // More than what the world was opened with would be refused.
    const auto most = cp_layer_renderer_configuration_get_max_render_quality(cp_layer_renderer_get_configuration(layer));
    cp_layer_renderer_set_render_quality(layer, std::min(LayerQuality::of(step), most));
}

}  // namespace vw::client
