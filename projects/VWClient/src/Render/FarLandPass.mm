#include <VWClient/Render/FarLandPass.hpp>

#include <VWClient/Render/PlacedPiece.hpp>
#include <VWClient/Render/Upload.hpp>
#include <VWClientCore/Land/FarSight.hpp>
#include <VWClientCore/Land/LandScene.hpp>

namespace vw::client {
namespace {

static_assert(static_cast<std::uint32_t>(VWFarSkirtHangs) == FarMesh::kHangs &&
              VWLandPointsPerSide == FarMesh::kPointsPerSide);

constexpr auto kBlocksPerSide = static_cast<std::int64_t>(FarMesh::kBlocksPerSide);

PieceShape shape_of(const OverviewTileId& tile, const DrawnLand& near) {
    return LandScene{near.ground.land().origin}.shape_of(tile);
}

double distance_from(simd_float3 eye, const PieceShape& shape) {
    return shape.distance_from({eye.x, eye.y, eye.z});
}

bool is_in_sight(const OverviewTileId& tile, const DrawnLand& near, simd_float3 eye) {
    return distance_from(eye, shape_of(tile, near)) < double{FarSight::metres_of(tile.level)};
}

}  // namespace

FarLandPass::FarLandPass(const PipelineFactory& factory, id<MTLDevice> device)
    : pipeline_(factory.make_pipeline(@"far_land_vertex", @"far_land_fragment", Blending::Opaque)),
      depth_(factory.make_depth_state(DepthUse::TestAndWrite)) {
    for (const std::size_t cell : {1U, 2U, 4U}) {
        triangles_.emplace(cell, upload(device, FarMesh::triangles(cell)));
    }
}

void FarLandPass::encode(id<MTLRenderCommandEncoder> encoder, const FarLand& far,
                         const DrawnLand& near, simd_float3 eye, const ViewBounds& bounds) {
    shown_.clear();
    for (const auto& [id, patch] : far.patches) {
        if (!is_in_sight(id, near, eye)) {
            continue;
        }
        if (auto tile = show(id, *patch, {far, near, eye, bounds})) {
            shown_.push_back(*tile);
        }
    }
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    for (const auto& tile : shown_) {
        encode_tile(encoder, tile);
    }
}

std::optional<FarLandPass::Shown> FarLandPass::show(const OverviewTileId& id, const FarPatch& patch,
                                                    const Scene& scene) {
    const auto shape = shape_of(id, scene.near);
    const auto may_see = [&](const PieceShape& part, const FarMesh::Reach& reach) {
        return PlacedPiece::is_in_view(scene.bounds, part, reach.lowest, reach.highest);
    };
    if (!may_see(shape, patch.whole)) {
        return std::nullopt;
    }
    const auto is_covered = [&](std::int64_t x, std::int64_t z) {
        if (id.level == OverviewTileId::kNear) {
            return scene.near.patches.contains(TerrainChunkId{x, z});
        }
        const OverviewTileId finer{.level = OverviewTileId::kNear, .x = x, .z = z};
        return scene.far.patches.contains(finer) && is_in_sight(finer, scene.near, scene.eye);
    };
    Shown tile{PlacedPiece::of(shape, static_cast<float>(id.step_metres()), kSeaLevelMetres), &patch, {}};
    constexpr auto kBlockShare = 1.0 / static_cast<double>(kBlocksPerSide);
    for (std::size_t block = 0; block < FarMesh::kBlocks; ++block) {
        const auto column = static_cast<std::int64_t>(block) % kBlocksPerSide;
        const auto row = static_cast<std::int64_t>(block) / kBlocksPerSide;
        const auto part = shape.part(static_cast<double>(column) * kBlockShare,
                                     static_cast<double>(row) * kBlockShare, kBlockShare);
        const auto metres = static_cast<float>(distance_from(scene.eye, part));
        if (metres < FarSight::metres_of(id.level) &&
            !is_covered(id.x * kBlocksPerSide + column, id.z * kBlocksPerSide + row) &&
            may_see(part, patch.blocks[block])) {
            tile.cells[block] = FarSight::cell_at(id.level, metres);
        }
    }
    return tile;
}

void FarLandPass::encode_tile(id<MTLRenderCommandEncoder> encoder, const Shown& tile) const {
    [encoder setVertexBuffer:tile.patch->points offset:0 atIndex:VWBufferIndexVertices];
    [encoder setVertexBytes:&tile.piece length:sizeof(tile.piece) atIndex:VWBufferIndexLand];
    FarMesh::each_run(
        [&](std::size_t block) { return tile.cells[block]; },
        [&](std::size_t cell, std::size_t first, std::size_t count) {
            const auto per_block = FarMesh::indices_per_block(cell);
            [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                                indexCount:count * per_block
                                 indexType:MTLIndexTypeUInt16
                               indexBuffer:triangles_.at(cell)
                         indexBufferOffset:first * per_block * sizeof(std::uint16_t)];
        });
}

}  // namespace vw::client
