#include <VWClient/Map/MapSheetPass.hpp>

#include <VWClient/Render/ShaderTypes.h>
#include <VWClient/Render/Upload.hpp>
#include <VWClientCore/Land/LandMesh.hpp>
#include <VWClientCore/Map/MapSheet.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::client {
namespace {

constexpr MTLPixelFormat kFormat = MTLPixelFormatRGBA8Unorm_sRGB;

/// Cells of 2 m, as a pixel is a metre.
constexpr std::size_t kLevel = 1;

/// Seen from above, the skirts of a chunk are not there.
std::vector<std::uint32_t> triangles_without_skirts() {
    auto triangles = LandMesh::triangles(kLevel);
    const auto end = std::ranges::find_if(
        triangles, [](std::uint32_t point) { return point >= LandMesh::kGridPoints; });
    triangles.resize(static_cast<std::size_t>(end - triangles.begin()) / 3 * 3);
    return triangles;
}

id<MTLRenderPipelineState> make_pipeline(id<MTLDevice> device, NSString* vertex) {
    id<MTLLibrary> library = [device newDefaultLibrary];
    MTLRenderPipelineDescriptor* descriptor = [MTLRenderPipelineDescriptor new];
    descriptor.label = vertex;
    descriptor.vertexFunction = [library newFunctionWithName:vertex];
    descriptor.fragmentFunction = [library newFunctionWithName:@"map_land_fragment"];
    descriptor.colorAttachments[0].pixelFormat = kFormat;
    NSError* error = nil;
    id<MTLRenderPipelineState> pipeline = [device newRenderPipelineStateWithDescriptor:descriptor
                                                                                 error:&error];
    NSCAssert(pipeline != nil, @"Pipeline %@ failed: %@", vertex, error);
    return pipeline;
}

id<MTLTexture> make_picture(id<MTLDevice> device) {
    MTLTextureDescriptor* descriptor =
        [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:kFormat
                                                           width:MapSheet::kPixelsPerSide
                                                          height:MapSheet::kPixelsPerSide
                                                       mipmapped:YES];
    descriptor.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
    descriptor.storageMode = MTLStorageModePrivate;
    return [device newTextureWithDescriptor:descriptor];
}

}  // namespace

MapSheetPass::MapSheetPass(id<MTLDevice> device)
    : land_pipeline_(make_pipeline(device, @"map_land_vertex")),
      built_in_pipeline_(make_pipeline(device, @"map_built_in_vertex")),
      picture_(make_picture(device)) {
    const auto triangles = triangles_without_skirts();
    triangles_ = upload(device, triangles);
    index_count_ = triangles.size();
}

void MapSheetPass::draw(id<MTLCommandBuffer> commands, const MapMoment& moment,
                        const TerrainPass& built_in, const MapLens::Place& middle) const {
    MTLRenderPassDescriptor* pass = [MTLRenderPassDescriptor renderPassDescriptor];
    pass.colorAttachments[0].texture = picture_;
    pass.colorAttachments[0].loadAction = MTLLoadActionClear;
    pass.colorAttachments[0].storeAction = MTLStoreActionStore;
    pass.colorAttachments[0].clearColor = MTLClearColorMake(0, 0, 0, 0);

    id<MTLRenderCommandEncoder> encoder = [commands renderCommandEncoderWithDescriptor:pass];
    encoder.label = @"Land from above";
    const VWMapSheet sheet{{middle.x, middle.z}, MapSheet::kMetres,
                           moment.world.ground.sea_level(), moment.ground_offset};
    [encoder setVertexBytes:&sheet length:sizeof(sheet) atIndex:VWMapBufferIndexSheet];
    [encoder setFragmentBytes:&sheet length:sizeof(sheet) atIndex:VWMapBufferIndexSheet];
    if (const auto* land = moment.world.ground.server_land()) {
        draw_chunks(encoder, *land, middle);
    } else {
        [encoder setRenderPipelineState:built_in_pipeline_];
        built_in.draw(encoder);
    }
    [encoder endEncoding];

    id<MTLBlitCommandEncoder> blit = [commands blitCommandEncoder];
    [blit generateMipmapsForTexture:picture_];
    [blit endEncoding];
}

void MapSheetPass::draw_chunks(id<MTLRenderCommandEncoder> encoder, const DrawnLand& land,
                               const MapLens::Place& middle) const {
    constexpr auto kSize = static_cast<float>(TerrainChunkId::kSizeMetres);
    constexpr auto kReach = (MapSheet::kMetres + kSize) / 2;
    [encoder setRenderPipelineState:land_pipeline_];
    for (const auto& [chunk, patch] : land.patches) {
        const auto offset = offset_between(land.ground.land().origin, chunk.corner());
        if (std::abs(offset.x() + kSize / 2 - middle.x) >= kReach ||
            std::abs(offset.z() + kSize / 2 - middle.z) >= kReach) {
            continue;
        }
        const simd_float3 corner{offset.x(), offset.y(), offset.z()};
        [encoder setVertexBuffer:patch->points offset:0 atIndex:VWBufferIndexVertices];
        [encoder setVertexBytes:&corner length:sizeof(corner) atIndex:VWMapBufferIndexCorner];
        [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                            indexCount:index_count_
                             indexType:MTLIndexTypeUInt32
                           indexBuffer:triangles_
                     indexBufferOffset:0];
    }
}

}  // namespace vw::client
