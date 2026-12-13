#include <VWClient/Render/SkinCanvas.hpp>

#include <VWClientCore/Look/Tone.hpp>

#include <algorithm>
#include <cstring>
#include <utility>
#include <iterator>

namespace vw::client {
namespace {

constexpr MTLPixelFormat kFormat = MTLPixelFormatRGBA8Unorm_sRGB;
constexpr NSUInteger kPointBytes = 4;

simd_float4 simd_of(const SkinTemplate::Area& area) {
    return {area.left, area.top, area.right, area.bottom};
}

/// Empty points get the color of what is around them, as packed pictures mix neighbours.
void make_plain(std::vector<scan::Pixels>& sizes) {
    for (auto size = sizes.rbegin(); size != sizes.rend(); ++size) {
        for (std::size_t i = 0; i < size->points.size(); ++i) {
            auto& point = size->points[i];
            if (point[3] == 0 && size != sizes.rbegin()) {
                const auto& smaller = *std::prev(size);
                const auto& around = smaller.points[i / size->width / 2 * smaller.width + i % size->width / 2];
                point = {around[0], around[1], around[2], 0};
            } else if (point[3] > 0 && point[3] < 255) {
                const auto light = Tone::to_light(static_cast<std::uint32_t>(point[0] << 16 | point[1] << 8 | point[2]));
                const auto more = 255.0F / static_cast<float>(point[3]);
                const auto color = Tone::to_color({light.x * more, light.y * more, light.z * more});
                point = {static_cast<std::uint8_t>(color >> 16U), static_cast<std::uint8_t>(color >> 8U & 255U),
                         static_cast<std::uint8_t>(color & 255U), point[3]};
            }
        }
    }
}

void draw_squares(id<MTLRenderCommandEncoder> encoder, NSUInteger count) {
    [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:count];
}

}  // namespace

SkinCanvas::SkinCanvas(id<MTLDevice> device, id<MTLLibrary> shaders)
    : queue_([device newCommandQueue]),
      usual_(make(shaders, @"usual_skin_vertex", @"usual_skin_fragment", Blend::None)),
      marked_(make(shaders, @"marked_skin_vertex", @"usual_skin_fragment", Blend::None)),
      plain_(make(shaders, @"usual_skin_vertex", @"plain_picture_fragment", Blend::None)),
      drawn_(make(shaders, @"skin_step_vertex", @"skin_picture_fragment", Blend::Over)),
      taken_away_(make(shaders, @"usual_skin_vertex", @"left_out_fragment", Blend::Away)) {}

id<MTLRenderPipelineState> SkinCanvas::make(id<MTLLibrary> shaders, NSString* vertex, NSString* fragment,
                                            Blend blend) const {
    MTLRenderPipelineDescriptor* descriptor = [[MTLRenderPipelineDescriptor alloc] init];
    descriptor.vertexFunction = [shaders newFunctionWithName:vertex];
    descriptor.fragmentFunction = [shaders newFunctionWithName:fragment];
    MTLRenderPipelineColorAttachmentDescriptor* color = descriptor.colorAttachments[0];
    color.pixelFormat = kFormat;
    color.blendingEnabled = blend != Blend::None;
    color.sourceRGBBlendFactor = blend == Blend::Away ? MTLBlendFactorZero : MTLBlendFactorOne;
    color.sourceAlphaBlendFactor = color.sourceRGBBlendFactor;
    color.destinationRGBBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
    color.destinationAlphaBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
    NSError* error = nil;
    id<MTLRenderPipelineState> made = [queue_.device newRenderPipelineStateWithDescriptor:descriptor error:&error];
    NSCAssert(made != nil, @"There is no pipeline for skin: %@", error);
    return made;
}

void SkinCanvas::start(NSUInteger side) {
    MTLTextureDescriptor* descriptor = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:kFormat
                                                                                          width:side
                                                                                         height:side
                                                                                      mipmapped:YES];
    descriptor.storageMode = MTLStorageModePrivate;
    descriptor.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
    picture_ = [queue_.device newTextureWithDescriptor:descriptor];
    MTLRenderPassDescriptor* pass = [MTLRenderPassDescriptor renderPassDescriptor];
    pass.colorAttachments[0].texture = picture_;
    pass.colorAttachments[0].loadAction = MTLLoadActionClear;
    pass.colorAttachments[0].storeAction = MTLStoreActionStore;
    pass.colorAttachments[0].clearColor = MTLClearColorMake(0, 0, 0, 0);
    commands_ = [queue_ commandBuffer];
    encoder_ = [commands_ renderCommandEncoderWithDescriptor:pass];
}

void SkinCanvas::draw_usual(const PictureLibrary& pictures, const SkinMesh& mesh, const VWUsualSkin& skin) {
    pictures.bind(encoder_);
    [encoder_ setVertexBytes:&skin length:sizeof(skin) atIndex:VWSkinBufferUsual];
    [encoder_ setFragmentBytes:&skin length:sizeof(skin) atIndex:VWSkinBufferUsual];
    [encoder_ setRenderPipelineState:usual_];
    draw_squares(encoder_, 1);
    if (skin.dye.w == 0.0F) {
        return;
    }
    // Once more where there are points, as only these know of lips and cheeks.
    [encoder_ setRenderPipelineState:marked_];
    [encoder_ setVertexBuffer:mesh.points offset:0 atIndex:VWSkinBufferPoints];
    for (const auto& level : mesh.levels) {
        if (level.solid.count > 0) {
            [encoder_ drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                                 indexCount:level.solid.count
                                  indexType:MTLIndexTypeUInt16
                                indexBuffer:mesh.indices
                          indexBufferOffset:level.solid.first * sizeof(std::uint16_t)
                              instanceCount:1
                                 baseVertex:static_cast<NSInteger>(level.points.first)
                               baseInstance:0];
        }
    }
}

void SkinCanvas::draw_plain(id<MTLTexture> picture) {
    [encoder_ setRenderPipelineState:plain_];
    [encoder_ setFragmentTexture:picture atIndex:VWSkinTexturePicture];
    draw_squares(encoder_, 1);
}

void SkinCanvas::draw(id<MTLTexture> picture, std::span<const SkinTemplate::Step> steps) {
    if (steps.empty()) {
        return;
    }
    std::vector<VWSkinStep> drawn;
    std::ranges::transform(steps, std::back_inserter(drawn), [](const SkinTemplate::Step& step) {
        return VWSkinStep{simd_of(step.from), simd_of(step.to), step.is_turned ? 1U : 0U};
    });
    [encoder_ setRenderPipelineState:drawn_];
    [encoder_ setVertexBuffer:upload(queue_.device, drawn) offset:0 atIndex:VWSkinBufferSteps];
    [encoder_ setFragmentTexture:picture atIndex:VWSkinTexturePicture];
    draw_squares(encoder_, drawn.size());
}

void SkinCanvas::take_away(id<MTLTexture> picture) {
    [encoder_ setRenderPipelineState:taken_away_];
    [encoder_ setFragmentTexture:picture atIndex:VWSkinTexturePicture];
    draw_squares(encoder_, 1);
}

id<MTLTexture> SkinCanvas::finish() {
    [encoder_ endEncoding];
    id<MTLBlitCommandEncoder> blit = [commands_ blitCommandEncoder];
    [blit generateMipmapsForTexture:picture_];
    [blit endEncoding];
    [commands_ commit];
    [commands_ waitUntilCompleted];
    // Nothing stays here until the next one, as that may be never.
    encoder_ = nil;
    commands_ = nil;
    return std::exchange(picture_, nil);
}

std::vector<scan::Pixels> SkinCanvas::read(id<MTLTexture> picture) {
    const auto side = picture.width;
    // All smaller sizes together are a third of it.
    id<MTLBuffer> seen = [queue_.device newBufferWithLength:side * side * kPointBytes * 3 / 2
                                                    options:MTLResourceStorageModeShared];
    id<MTLCommandBuffer> commands = [queue_ commandBuffer];
    id<MTLBlitCommandEncoder> blit = [commands blitCommandEncoder];
    NSUInteger first = 0;
    for (NSUInteger level = 0; level < picture.mipmapLevelCount; ++level) {
        const auto here = side >> level;
        [blit copyFromTexture:picture
                         sourceSlice:0
                         sourceLevel:level
                        sourceOrigin:MTLOriginMake(0, 0, 0)
                          sourceSize:MTLSizeMake(here, here, 1)
                            toBuffer:seen
                   destinationOffset:first
              destinationBytesPerRow:here * kPointBytes
            destinationBytesPerImage:here * here * kPointBytes];
        first += here * here * kPointBytes;
    }
    [blit endEncoding];
    [commands commit];
    [commands waitUntilCompleted];
    std::vector<scan::Pixels> sizes;
    const auto* bytes = static_cast<const std::byte*>(seen.contents);
    for (auto here = static_cast<std::uint32_t>(side); here > 0; here /= 2) {
        auto& size = sizes.emplace_back(here, here);
        size.points.resize(std::size_t{here} * here);
        std::memcpy(size.points.data(), bytes, size.points.size() * kPointBytes);
        bytes += size.points.size() * kPointBytes;
    }
    make_plain(sizes);
    return sizes;
}

}  // namespace vw::client
