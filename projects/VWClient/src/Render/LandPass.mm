#include <VWClient/Render/LandPass.hpp>

#include <VWClient/Render/PlacedPiece.hpp>
#include <VWClient/Render/Upload.hpp>
#include <VWClientCore/Land/LandDetail.hpp>
#include <VWClientCore/Land/LandScene.hpp>

namespace vw::client {

static_assert(VWLandPointsPerSide == LandMesh::kPointsPerSide);

LandPass::LandPass(const PipelineFactory& factory, id<MTLDevice> device)
    : worked_out_(factory.make_paintable(@"land_vertex", @"terrain_fragment", Blending::Opaque)),
      kept_(factory.make_pipeline(@"land_vertex", @"kept_land_fragment", Blending::Opaque)),
      depth_(factory.make_depth_state(DepthUse::TestAndWrite)) {
    for (std::size_t level = 0; level < levels_.size(); ++level) {
        const auto triangles = LandMesh::triangles(level);
        levels_[level] = {upload(device, triangles), triangles.size()};
    }
}

void LandPass::encode(id<MTLRenderCommandEncoder> encoder, const DrawnLand& land,
                      const LandScene& scene, const LandSight& sight, Look look) const {
    const auto& eye = sight.eye;
    [encoder setRenderPipelineState:look == Look::Kept ? kept_ : worked_out_.get(look == Look::Painted)];
    [encoder setDepthStencilState:depth_];
    for (const auto& [chunk, patch] : land.patches) {
        const auto shape = scene.shape_of(chunk);
        if (!PlacedPiece::is_in_view(sight.bounds, shape, patch->lowest, patch->highest)) {
            continue;
        }
        const auto& level =
            levels_[LandDetail::level_at(shape.distance_from({eye.x, eye.y, eye.z}) / double{sight.nearness})];
        const auto piece = PlacedPiece::of(shape, 1.0F, kSeaLevelMetres);
        [encoder setVertexBuffer:patch->points offset:0 atIndex:VWBufferIndexVertices];
        [encoder setVertexBytes:&piece length:sizeof(piece) atIndex:VWBufferIndexLand];
        [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                            indexCount:level.index_count
                             indexType:MTLIndexTypeUInt32
                           indexBuffer:level.triangles
                     indexBufferOffset:0];
    }
}

}  // namespace vw::client
