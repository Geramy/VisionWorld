#include <VWClient/Render/LandPass.hpp>

#include <VWClient/Render/Upload.hpp>
#include <VWClientCore/Land/BareRock.hpp>
#include <VWClientCore/Land/LandDetail.hpp>

namespace vw::client {

static_assert(VWLandPointsPerSide == LandMesh::kPointsPerSide);
static_assert(VW_ROCK_FROM_METRES == BareRock::kFromMetres && VW_ROCK_STEEP_METRES == BareRock::kSteepMetres &&
              VW_ROCK_UPRIGHT == BareRock::kUpright && VW_ROCK_NOISE_METRES == BareRock::kNoiseMetres);

LandPass::LandPass(const PipelineFactory& factory, id<MTLDevice> device)
    : worked_out_(factory.make_paintable(@"land_vertex", @"terrain_fragment", Blending::Opaque)),
      kept_(factory.make_pipeline(@"land_vertex", @"kept_land_fragment", Blending::Opaque)),
      kept_soft_(factory.make_pipeline(@"land_vertex", @"kept_soft_land_fragment", Blending::Opaque)),
      depth_(factory.make_depth_state(DepthUse::Ground)) {
    for (std::size_t level = 0; level < levels_.size(); ++level) {
        const auto triangles = LandMesh::triangles(level);
        levels_[level] = {upload(device, triangles, @"Land: triangles"), triangles.size()};
    }
}

id<MTLRenderPipelineState> LandPass::pipeline_for(const LandPatch& patch, Look look) const {
    if (look == Look::Kept || look == Look::KeptWhole) {
        return look == Look::Kept && !patch.has_rock ? kept_soft_ : kept_;
    }
    return worked_out_.get(look == Look::Painted);
}

void LandPass::encode(id<MTLRenderCommandEncoder> encoder, std::span<const PlacedPatch> land, const LandSight& sight,
                      Look look, const KeptGroundPictures& kept) const {
    const auto& eye = sight.eye;
    [encoder setDepthStencilState:depth_];
    id<MTLRenderPipelineState> used = nil;
    for (const auto& placed : land) {
        if (!placed.is_in_view(sight.bounds)) {
            continue;
        }
        if (id<MTLRenderPipelineState> pipeline = pipeline_for(*placed.patch, look); pipeline != used) {
            [encoder setRenderPipelineState:pipeline];
            used = pipeline;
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
