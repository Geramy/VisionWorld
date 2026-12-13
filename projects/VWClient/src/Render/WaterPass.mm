#include <VWClient/Render/WaterPass.hpp>

#include <VWClient/Render/ShaderTypes.h>
#include <VWClientCore/Land/WaterMesh.hpp>
#include <VWShared/Core/WorldPosition.hpp>

namespace vw::client {

static_assert(sizeof(WaterPoint) == 3 * sizeof(float));

WaterPass::WaterPass(const PipelineFactory& factory)
    : pipeline_(factory.make_pipeline(@"water_vertex", @"water_fragment", Blending::Transparent)),
      river_pipeline_(factory.make_pipeline(@"river_vertex", @"water_fragment", Blending::Transparent)),
      depth_(factory.make_depth_state(DepthUse::TestAndWrite)) {}

void WaterPass::encode(id<MTLRenderCommandEncoder> encoder) const {
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:6];
}

void WaterPass::encode_rivers(id<MTLRenderCommandEncoder> encoder, const DrawnLand& near,
                              std::span<const FarLandPass::Shown> far,
                              const ViewBounds& bounds) const {
    constexpr auto kSize = static_cast<float>(TerrainChunkId::kSizeMetres);
    [encoder setRenderPipelineState:river_pipeline_];
    [encoder setDepthStencilState:depth_];
    for (const auto& tile : far) {
        if (tile.patch->water != nil) {
            encode_far_rivers(encoder, tile);
        }
    }
    for (const auto& [chunk, patch] : near.patches) {
        const auto offset = offset_between(near.ground.land().origin, chunk.corner());
        const simd_float3 corner{offset.x(), offset.y(), offset.z()};
        if (patch->water == nil || !bounds.may_see(corner + simd_float3{0, patch->lowest, 0},
                                                   corner + simd_float3{kSize, patch->highest, kSize})) {
            continue;
        }
        [encoder setVertexBuffer:patch->water offset:0 atIndex:VWBufferIndexVertices];
        [encoder setVertexBytes:&corner length:sizeof(corner) atIndex:VWBufferIndexLand];
        [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:patch->water_points];
    }
}

void WaterPass::encode_far_rivers(id<MTLRenderCommandEncoder> encoder,
                                  const FarLandPass::Shown& tile) {
    const auto& starts = tile.patch->water_starts;
    [encoder setVertexBuffer:tile.patch->water offset:0 atIndex:VWBufferIndexVertices];
    [encoder setVertexBytes:&tile.corner length:sizeof(tile.corner) atIndex:VWBufferIndexLand];
    FarMesh::each_run([&](std::size_t block) { return tile.cells[block] != 0 ? 1U : 0U; },
                      [&](std::size_t /*cell*/, std::size_t first, std::size_t count) {
                          if (starts[first] == starts[first + count]) {
                              return;
                          }
                          [encoder drawPrimitives:MTLPrimitiveTypeTriangle
                                      vertexStart:starts[first]
                                      vertexCount:starts[first + count] - starts[first]];
                      });
}

}  // namespace vw::client
