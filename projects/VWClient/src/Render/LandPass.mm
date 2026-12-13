#include <VWClient/Render/LandPass.hpp>

#include <VWClient/Render/Upload.hpp>
#include <VWClientCore/Land/LandDetail.hpp>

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

void LandPass::encode(id<MTLRenderCommandEncoder> encoder, std::span<const PlacedPatch> land, const LandSight& sight,
                      Look look, const KeptGroundPictures& kept) const {
    const auto& eye = sight.eye;
    [encoder setRenderPipelineState:look == Look::Kept ? kept_ : worked_out_.get(look == Look::Painted)];
    [encoder setDepthStencilState:depth_];
    for (const auto& placed : land) {
        if (!placed.is_in_view(sight.bounds)) {
            continue;
        }
        const auto& level =
            levels_[LandDetail::level_at(placed.shape.distance_from({eye.x, eye.y, eye.z}) / double{sight.nearness})];
        [encoder setVertexBuffer:placed.patch->points offset:0 atIndex:VWBufferIndexVertices];
        auto piece = placed.piece;
        piece.kept_corner = kept.corner_of(placed.id);
        [encoder setVertexBytes:&piece length:sizeof(piece) atIndex:VWBufferIndexLand];
        [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                            indexCount:level.index_count
                             indexType:MTLIndexTypeUInt32
                           indexBuffer:level.triangles
                     indexBufferOffset:0];
    }
}

}  // namespace vw::client
