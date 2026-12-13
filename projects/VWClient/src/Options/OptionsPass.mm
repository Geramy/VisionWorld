#include <VWClient/Options/OptionsPass.hpp>

#include <VWClient/Render/ShaderTypes.h>
#include <VWClient/Sign/PictureUpload.hpp>

namespace vw::client {
namespace {

struct Edges {
    simd_float3 centre;
    simd_float3 right;
    simd_float3 up;
};

Edges edges_of(const Panel& panel) {
    const auto vector = [](const wire::Vec3& v) { return simd_float3{v.x(), v.y(), v.z()}; };
    return {vector(panel.centre), vector(panel.right), vector(panel.up)};
}

}  // namespace

OptionsPass::OptionsPass(const PipelineFactory& factory, id<MTLDevice> device, OptionsLink& link)
    : device_(device),
      pipeline_(factory.make_pipeline(@"options_vertex", @"options_fragment",
                                      Blending::Transparent)),
      depth_(factory.make_depth_state(DepthUse::CoverAll)),
      link_(link) {}

void OptionsPass::encode(id<MTLRenderCommandEncoder> encoder,
                         const std::optional<OptionsMoment>& options) {
    take_picture();
    if (!is_painted(options)) {
        if (number_ == shown_) {
            // Each page gets another number and is painted anew.
            picture_ = nil;
        }
        return;
    }
    shown_ = number_;
    const auto edges = edges_of(options->board.panel());
    VWOptions shape{edges.centre, edges.right, edges.up, {-1.0F, -1.0F}};
    if (options->pressed) {
        const auto& shown = options->board.shown();
        const auto bottom = shown.down_to(*options->pressed + 1);
        shape.pressed = simd_float2{bottom - OptionLook::kRow, bottom} / shown.height();
    }
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder setVertexBytes:&shape length:sizeof(shape) atIndex:VWBufferIndexOptions];
    [encoder setFragmentBytes:&shape length:sizeof(shape) atIndex:VWBufferIndexOptions];
    [encoder setFragmentTexture:picture_ atIndex:VWTextureIndexPicture];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
}

VWGazeArea OptionsPass::area_of(const Panel& panel) {
    const auto edges = edges_of(panel);
    return {edges.centre, edges.right, edges.up, simd_length(edges.up), 0};
}

void OptionsPass::take_picture() {
    auto* news = link_.pictures.take();
    if (news == nullptr || news->picture == nullptr) {
        return;
    }
    picture_ = PictureUpload::sign(device_, *news->picture);
    number_ = news->number;
    news->picture = nullptr;
}

}  // namespace vw::client
