#include <VWClient/Render/LandPass.hpp>

#include <VWClient/Render/ShaderTypes.h>
#include <VWClient/Render/Upload.hpp>
#include <VWClientCore/Land/LandDetail.hpp>
#include <VWShared/Core/WorldPosition.hpp>

namespace vw::client {

static_assert(VWLandPointsPerSide == LandMesh::kPointsPerSide);

LandPass::LandPass(const PipelineFactory& factory, id<MTLDevice> device)
    : pipeline_(factory.make_pipeline(@"land_vertex", @"terrain_fragment", Blending::Opaque)),
      depth_(factory.make_depth_state(DepthUse::TestAndWrite)) {
    for (std::size_t level = 0; level < levels_.size(); ++level) {
        const auto triangles = LandMesh::triangles(level);
        levels_[level] = {upload(device, triangles), triangles.size()};
    }
}

void LandPass::encode(id<MTLRenderCommandEncoder> encoder, const DrawnLand& land, simd_float3 eye,
                      const ViewBounds& bounds) const {
    constexpr auto kSize = static_cast<float>(TerrainChunkId::kSizeMetres);
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    for (const auto& [chunk, patch] : land.patches) {
        const auto offset = offset_between(land.ground.land().origin, chunk.corner());
        const simd_float3 corner{offset.x(), offset.y(), offset.z()};
        if (!bounds.may_see(corner + simd_float3{0, patch->lowest, 0},
                            corner + simd_float3{kSize, patch->highest, kSize})) {
            continue;
        }
        const auto& level = levels_[LandDetail::level_at(
            LandDetail::distance_to_chunk(eye.x - corner.x, eye.z - corner.z))];
        [encoder setVertexBuffer:patch->points offset:0 atIndex:VWBufferIndexVertices];
        [encoder setVertexBytes:&corner length:sizeof(corner) atIndex:VWBufferIndexLand];
        [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                            indexCount:level.index_count
                             indexType:MTLIndexTypeUInt32
                           indexBuffer:level.triangles
                     indexBufferOffset:0];
    }
}

}  // namespace vw::client
