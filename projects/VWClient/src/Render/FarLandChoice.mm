#include <VWClient/Render/FarLandChoice.hpp>

#include <VWClient/Render/PlacedPiece.hpp>
#include <VWClientCore/Land/FarSight.hpp>

namespace vw::client {
namespace {

/// The finest land that this decides about is more than a hundred metres away.
constexpr float kStepMetres = 4.0F;

constexpr auto kBlocksPerSide = static_cast<std::uint32_t>(FarMesh::kBlocksPerSide);

double distance_from(simd_float3 eye, const PieceShape& shape) {
    return shape.distance_from({eye.x, eye.y, eye.z});
}

bool is_in_sight(const globe::PieceId& tile, const PieceShape& shape, simd_float3 eye) {
    return distance_from(eye, shape) < double{FarSight::metres_of(tile.level)};
}

FarLandChoice::Box box_of(const PieceShape& shape, const FarMesh::Reach& reach) {
    const auto [low, high] = shape.box(reach.lowest, reach.highest);
    return {PlacedPiece::vector_of(low), PlacedPiece::vector_of(high)};
}

}  // namespace

const std::vector<FarLandChoice::Tile>& FarLandChoice::tiles_for(const Land& land, simd_float3 eye,
                                                                 float nearness) {
    if (land.number == land_number_ && nearness == nearness_ && simd_distance(eye, eye_) < kStepMetres) {
        return tiles_;
    }
    land_number_ = land.number;
    eye_ = eye;
    nearness_ = nearness;
    tiles_.clear();
    for (const auto& [id, patch] : land.far.patches) {
        const auto shape = land.places.shape_of(id);
        if (is_in_sight(id, shape, eye)) {
            tiles_.push_back(tile_for(id, *patch, shape, land, eye, nearness));
        }
    }
    return tiles_;
}

FarLandChoice::Tile FarLandChoice::tile_for(const globe::PieceId& id, const FarPatch& patch, const PieceShape& shape,
                                            const Land& land, simd_float3 eye, float nearness) {
    // A block is as large as one piece of the next finer land.
    static_assert(OverviewTile::kFar + 3 == OverviewTile::kNear &&
                  OverviewTile::kNear + 3 == globe::PieceId::kFinest && kBlocksPerSide == 1U << 3U);
    const auto is_covered = [&](std::uint32_t column, std::uint32_t row) {
        const globe::PieceId finer{.patch = id.patch,
                                   .level = static_cast<std::uint8_t>(id.level + 3),
                                   .column = id.column * kBlocksPerSide + column,
                                   .row = id.row * kBlocksPerSide + row};
        if (id.level == OverviewTile::kNear) {
            return land.near.patches.contains(finer);
        }
        return land.far.patches.contains(finer) && is_in_sight(finer, land.places.shape_of(finer), eye);
    };
    Tile tile{.piece = PlacedPiece::of(shape, static_cast<float>(id.cell_metres()), kSeaLevelMetres),
              .patch = &patch,
              .box = box_of(shape, patch.whole),
              .blocks = {}};
    constexpr auto kBlockShare = 1.0 / static_cast<double>(kBlocksPerSide);
    for (std::size_t block = 0; block < FarMesh::kBlocks; ++block) {
        const auto column = static_cast<std::uint32_t>(block) % kBlocksPerSide;
        const auto row = static_cast<std::uint32_t>(block) / kBlocksPerSide;
        const auto part = shape.part(static_cast<double>(column) * kBlockShare,
                                     static_cast<double>(row) * kBlockShare, kBlockShare);
        const auto metres = static_cast<float>(distance_from(eye, part));
        // A near tile takes the place of a whole block of the far one, so all of it has to be there.
        const bool is_near_enough = id.level == OverviewTile::kNear || metres < FarSight::metres_of(id.level);
        if (is_near_enough && !is_covered(column, row)) {
            const auto seen_from = metres / nearness;
            const auto cell = FarDetail::cell_for(patch.detail[block], FarSight::cell_at(id.level, seen_from),
                                                  static_cast<float>(id.cell_metres()), seen_from);
            tile.blocks.push_back({block, cell, box_of(part, patch.blocks[block])});
        }
    }
    return tile;
}

}  // namespace vw::client
