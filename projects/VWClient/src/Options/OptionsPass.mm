#include <VWClient/Options/OptionsPass.hpp>

#include <VWClient/Render/ShaderTypes.h>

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
        return;
    }
    const auto edges = edges_of(options->board.panel());
    VWOptions shape{edges.centre, edges.right, edges.up, {-1.0F, -1.0F}};
    if (options->pressed) {
        const auto rows = options->board.height_in_points();
        const auto bottom = OptionLook::height(*options->pressed + 1);
        shape.pressed = simd_float2{bottom - OptionLook::kRow, bottom} / rows;
    }
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder setVertexBytes:&shape length:sizeof(shape) atIndex:VWBufferIndexOptions];
    [encoder setFragmentBytes:&shape length:sizeof(shape) atIndex:VWBufferIndexOptions];
    [encoder setFragmentTexture:picture_ atIndex:VWTextureIndexPicture];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
}

void OptionsPass::add_rows(GazeAreas& areas, const std::optional<OptionsMoment>& options) const {
    constexpr std::uint64_t kMostRows = 256;
    if (!is_painted(options)) {
        return;
    }
    for (std::size_t i = 0; i < options->board.rows(); ++i) {
        const auto edges = edges_of(options->board.row(i));
        areas.add(options->number * kMostRows + i,
                  {edges.centre, edges.right, edges.up, simd_length(edges.up), 0});
    }
}

void OptionsPass::take_picture() {
    const auto* news = link_.pictures.take();
    if (news == nullptr || news->picture == nullptr) {
        return;
    }
    const auto& picture = *news->picture;
    MTLTextureDescriptor* descriptor =
        [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm_sRGB
                                                           width:picture.width
                                                          height:picture.height
                                                       mipmapped:NO];
    picture_ = [device_ newTextureWithDescriptor:descriptor];
    [picture_ replaceRegion:MTLRegionMake2D(0, 0, picture.width, picture.height)
                mipmapLevel:0
                  withBytes:picture.pixels.data()
                bytesPerRow:picture.width * 4];
    number_ = news->number;
}

}  // namespace vw::client
