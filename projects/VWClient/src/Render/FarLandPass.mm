#include <VWClient/Render/FarLandPass.hpp>

#include <VWClient/Render/ShaderTypes.h>
#include <VWClient/Render/Upload.hpp>
#include <VWClientCore/Land/FarSight.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

static_assert(static_cast<std::uint32_t>(VWFarSkirtHangs) == FarMesh::kHangs &&
              VWLandPointsPerSide == FarMesh::kPointsPerSide);

constexpr auto kBlocksPerSide = static_cast<std::int64_t>(FarMesh::kBlocksPerSide);

float metres_wide(const OverviewTileId& tile) {
    return static_cast<float>(tile.sectors_per_side()) * kSectorSizeMetres;
}

simd_float3 corner_of(const OverviewTileId& tile, const DrawnLand& near) {
    const auto offset = offset_between(near.ground.land().origin, tile.corner());
    return {offset.x(), offset.y(), offset.z()};
}

/// From the eye to a square, along the ground.
float distance_to(simd_float3 eye, simd_float3 corner, float side) {
    return std::hypot(std::max({corner.x - eye.x, eye.x - corner.x - side, 0.0F}),
                      std::max({corner.z - eye.z, eye.z - corner.z - side, 0.0F}));
}

bool is_in_sight(const OverviewTileId& tile, const DrawnLand& near, simd_float3 eye) {
    return distance_to(eye, corner_of(tile, near), metres_wide(tile)) < FarSight::metres_of(tile.level);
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
    const auto corner = corner_of(id, scene.near);
    const auto may_see = [&](simd_float3 from, float side, const FarMesh::Reach& reach) {
        return scene.bounds.may_see(from + simd_float3{0, reach.lowest, 0},
                                    from + simd_float3{side, reach.highest, side});
    };
    const auto side = metres_wide(id);
    if (!may_see(corner, side, patch.whole)) {
        return std::nullopt;
    }
    const auto is_covered = [&](std::int64_t x, std::int64_t z) {
        if (id.level == OverviewTileId::kNear) {
            return scene.near.patches.contains(TerrainChunkId{x, z});
        }
        const OverviewTileId finer{.level = OverviewTileId::kNear, .x = x, .z = z};
        return scene.far.patches.contains(finer) && is_in_sight(finer, scene.near, scene.eye);
    };
    Shown tile{corner, static_cast<float>(id.step_metres()), &patch, {}};
    const auto block_side = side / static_cast<float>(kBlocksPerSide);
    for (std::size_t block = 0; block < FarMesh::kBlocks; ++block) {
        const auto column = static_cast<std::int64_t>(block) % kBlocksPerSide;
        const auto row = static_cast<std::int64_t>(block) / kBlocksPerSide;
        const auto from = corner + simd_float3{static_cast<float>(column) * block_side, 0,
                                               static_cast<float>(row) * block_side};
        const auto metres = distance_to(scene.eye, from, block_side);
        if (metres < FarSight::metres_of(id.level) &&
            !is_covered(id.x * kBlocksPerSide + column, id.z * kBlocksPerSide + row) &&
            may_see(from, block_side, patch.blocks[block])) {
            tile.cells[block] = FarSight::cell_at(id.level, metres);
        }
    }
    return tile;
}

void FarLandPass::encode_tile(id<MTLRenderCommandEncoder> encoder, const Shown& tile) const {
    const VWFarTile place{tile.corner, tile.metres_apart};
    [encoder setVertexBuffer:tile.patch->points offset:0 atIndex:VWBufferIndexVertices];
    [encoder setVertexBytes:&place length:sizeof(place) atIndex:VWBufferIndexLand];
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
