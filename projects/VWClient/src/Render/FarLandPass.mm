#include <VWClient/Render/FarLandPass.hpp>

#include <VWClient/Render/Upload.hpp>

#include <bit>

namespace vw::client {
namespace {

static_assert(std::uint16_t{VWFarHangs} == FarMesh::kHangs && std::uint16_t{VWFarAlongSide} == FarMesh::kAlongSide &&
              VWLandPointsPerSide == FarMesh::kPointsPerSide && VWFarCellsPerBlock == FarMesh::kCellsPerBlock &&
              VWFarBlocksPerSide == FarMesh::kBlocksPerSide && VWFarSeamsPerSide == FarSeams::kPerSide &&
              VWFarBlockSides == FarMesh::kBlocks && VWFarWidestCells == FarMesh::kWidest);

/// What is drawn at once, as the shader counts it; see VWFarBlock.
class BlockList {
public:
    void add(std::uint32_t block) { blocks_[count_++] = static_cast<std::uint16_t>(block); }

    void draw(id<MTLRenderCommandEncoder> encoder, id<MTLBuffer> triangles) const {
        if (count_ == 0) {
            return;
        }
        [encoder setVertexBytes:blocks_.data() length:count_ * sizeof(std::uint16_t) atIndex:VWBufferIndexVertices];
        [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                            indexCount:triangles.length / sizeof(std::uint16_t)
                             indexType:MTLIndexTypeUInt16
                           indexBuffer:triangles
                     indexBufferOffset:0
                         instanceCount:count_];
    }

private:
    std::array<std::uint16_t, 4 * FarMesh::kBlocks> blocks_;
    std::size_t count_ = 0;
};

std::size_t place_of(std::size_t cell) {
    return static_cast<std::size_t>(std::countr_zero(cell));
}

}  // namespace

FarLandPass::FarLandPass(const PipelineFactory& factory, id<MTLDevice> device)
    : pipeline_(factory.make_paintable(@"far_land_vertex", @"far_land_fragment", Blending::Opaque)),
      depth_(factory.make_depth_state(DepthUse::Ground)) {
    for (std::size_t width = 0; width < FarMesh::kWidths; ++width) {
        ground_[width] = upload(device, FarMesh::ground(std::size_t{1} << width), @"Far land: ground");
        skirts_[width] = upload(device, FarMesh::skirt(std::size_t{1} << width), @"Far land: skirts");
    }
}

void FarLandPass::encode(id<MTLRenderCommandEncoder> encoder, const FarLandChoice::Land& land,
                         const LandSight& sight, bool is_painted) {
    shown_.clear();
    for (const auto& [id, tile] : choice_.tiles_for(land, sight.eye, sight.nearness)) {
        if (const auto blocks = blocks_in_view(tile, sight.bounds); blocks != 0) {
            shown_.push_back({&tile, blocks});
        }
    }
    [encoder setRenderPipelineState:pipeline_.get(is_painted)];
    [encoder setDepthStencilState:depth_];
    for (const auto& tile : shown_) {
        encode_tile(encoder, tile);
    }
}

std::uint64_t FarLandPass::blocks_in_view(const FarLandChoice::Tile& tile, const ViewBounds& bounds) {
    if (!tile.is_in_sight || !bounds.may_see(tile.box.low, tile.box.high)) {
        return 0;
    }
    std::uint64_t blocks = 0;
    for (std::size_t block = 0; block < FarMesh::kBlocks; ++block) {
        if (tile.is_drawn(block) &&
            (tile.boxes.empty() || bounds.may_see(tile.boxes[block].low, tile.boxes[block].high))) {
            blocks |= std::uint64_t{1} << block;
        }
    }
    return blocks;
}

void FarLandPass::encode_tile(id<MTLRenderCommandEncoder> encoder, const Shown& shown) const {
    const auto& tile = *shown.tile;
    [encoder setVertexBytes:&tile.shown length:sizeof(tile.shown) atIndex:VWBufferIndexLand];
    [encoder setFragmentBytes:&tile.shown length:sizeof(tile.shown) atIndex:VWBufferIndexLand];
    [encoder setVertexTexture:tile.patch->ground atIndex:VWTextureIndexPicture];
    [encoder setFragmentTexture:tile.patch->ground atIndex:VWTextureIndexPicture];
    std::array<BlockList, FarMesh::kWidths> ground;
    std::array<BlockList, FarMesh::kWidths> skirts;
    for (std::uint32_t block = 0; block < FarMesh::kBlocks; ++block) {
        if (shown.has(block)) {
            ground[place_of(tile.shown.cells[FarSeams::place_of(block)])].add(block);
        }
    }
    for (const auto& skirt : tile.skirts) {
        if (shown.has(skirt.block)) {
            skirts[place_of(skirt.cell)].add(skirt.block + VWFarBlockSides * static_cast<std::uint32_t>(skirt.side) +
                                             (skirt.is_deep ? std::uint32_t{VWFarDeep} : 0U));
        }
    }
    for (std::size_t width = 0; width < FarMesh::kWidths; ++width) {
        ground[width].draw(encoder, ground_[width]);
        skirts[width].draw(encoder, skirts_[width]);
    }
}

std::size_t FarLandPass::corners() const {
    std::size_t corners = 0;
    for (const auto& shown : shown_) {
        for (std::size_t block = 0; block < FarMesh::kBlocks; ++block) {
            if (shown.has(block)) {
                const auto cell = shown.tile->shown.cells[FarSeams::place_of(block)];
                corners += ground_[place_of(cell)].length / sizeof(std::uint16_t);
            }
        }
        for (const auto& skirt : shown.tile->skirts) {
            corners += shown.has(skirt.block) ? skirts_[place_of(skirt.cell)].length / sizeof(std::uint16_t) : 0;
        }
    }
    return corners;
}

}  // namespace vw::client
