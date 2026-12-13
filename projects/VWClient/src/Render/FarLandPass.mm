#include <VWClient/Render/FarLandPass.hpp>

#include <VWClient/Render/Upload.hpp>

namespace vw::client {
namespace {

static_assert(static_cast<std::uint32_t>(VWFarSkirtHangs) == FarMesh::kHangs &&
              VWLandPointsPerSide == FarMesh::kPointsPerSide);

}  // namespace

FarLandPass::FarLandPass(const PipelineFactory& factory, id<MTLDevice> device)
    : pipeline_(factory.make_paintable(@"far_land_vertex", @"far_land_fragment", Blending::Opaque)),
      depth_(factory.make_depth_state(DepthUse::Ground)) {
    for (const std::size_t cell : {1U, 2U, 4U}) {
        triangles_.emplace(cell, upload(device, FarMesh::triangles(cell), @"Far land: triangles"));
    }
}

void FarLandPass::encode(id<MTLRenderCommandEncoder> encoder, const FarLandChoice::Land& land,
                         const LandSight& sight, bool is_painted) {
    shown_.clear();
    for (const auto& tile : choice_.tiles_for(land, sight.eye, sight.nearness)) {
        if (const auto shown = show(tile, sight.bounds)) {
            shown_.push_back(*shown);
        }
    }
    [encoder setRenderPipelineState:pipeline_.get(is_painted)];
    [encoder setDepthStencilState:depth_];
    for (const auto& tile : shown_) {
        encode_tile(encoder, tile);
    }
}

std::optional<FarLandPass::Shown> FarLandPass::show(const FarLandChoice::Tile& tile, const ViewBounds& bounds) {
    if (!bounds.may_see(tile.box.low, tile.box.high)) {
        return std::nullopt;
    }
    Shown shown{tile.piece, tile.patch, {}};
    for (const auto& block : tile.blocks) {
        if (bounds.may_see(block.box.low, block.box.high)) {
            shown.cells[block.place] = block.cell;
        }
    }
    return shown;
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
