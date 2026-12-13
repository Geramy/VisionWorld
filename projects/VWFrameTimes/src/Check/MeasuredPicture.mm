#include <VWFrameTimes/Check/MeasuredPicture.hpp>

#include <VWClient/Performance/RouteView.hpp>
#include <VWClient/Terrain/PreviewTerrain.hpp>

namespace vw::frame_times {

using client::EyeTargets;

MeasuredPicture::MeasuredPicture(id<MTLDevice> device, id<MTLLibrary> library, NSURL* resources,
                                 EyeTargets::Size size)
    : size_(size),
      targets_(device, size),
      pipelines_(device, library, EyeTargets::formats()),
      ground_textures_(device, resources),
      terrain_(pipelines_, device, client::PreviewTerrain{}),
      sky_(pipelines_),
      water_(pipelines_) {}

void MeasuredPicture::encode(id<MTLCommandBuffer> commands) const {
    const auto uniforms = client::RouteView::uniforms(client::kRoute.front(), client::FrameParts::all(), size_);
    id<MTLRenderCommandEncoder> encoder = targets_.begin(commands, uniforms);
    ground_textures_.bind(encoder);
    terrain_.encode(encoder);
    sky_.encode(encoder, false);
    water_.encode(encoder, false);
    [encoder endEncoding];
}

}  // namespace vw::frame_times
