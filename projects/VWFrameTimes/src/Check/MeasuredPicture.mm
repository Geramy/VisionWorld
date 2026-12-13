#include <VWFrameTimes/Check/MeasuredPicture.hpp>

#include <VWClient/Performance/RouteView.hpp>
#include <VWClient/Render/GroundTextures.hpp>
#include <VWClient/Terrain/PreviewTerrain.hpp>

namespace vw::frame_times {

using client::EyeTargets;

namespace {

id<MTLTexture> load(id<MTLDevice> device, NSString* name) {
    return client::GroundTextures::load(device, [NSURL fileURLWithPath:@VW_MEASURED_GROUND], name);
}

}  // namespace

MeasuredPicture::MeasuredPicture(id<MTLDevice> device, id<MTLLibrary> library,
                                 EyeTargets::Size size)
    : size_(size),
      targets_(device, size),
      pipelines_(device, library, EyeTargets::formats()),
      ground_color_(load(device, @"ground-color.ktx")),
      ground_slope_(load(device, @"ground-slope.ktx")),
      terrain_(pipelines_, device, client::PreviewTerrain{}),
      sky_(pipelines_),
      water_(pipelines_) {}

void MeasuredPicture::encode(id<MTLCommandBuffer> commands) const {
    const auto uniforms = client::RouteView::uniforms(client::kRoute.front(), client::FrameParts::all(), size_);
    id<MTLRenderCommandEncoder> encoder = targets_.begin(commands, uniforms);
    // Where the shaders of that build look for them.
    [encoder setFragmentTexture:ground_color_ atIndex:0];
    [encoder setFragmentTexture:ground_slope_ atIndex:1];
    terrain_.encode(encoder);
    sky_.encode(encoder, false);
    water_.encode(encoder, false);
    [encoder endEncoding];
}

}  // namespace vw::frame_times
