#include <VWClient/Render/FarLandChoice.hpp>

#include <VWClient/Land/FarLandMaker.hpp>
#include <VWClient/Render/PlacedPiece.hpp>
#include <VWClientCore/Land/FarSight.hpp>
#include <VWClientCore/World/SceneMove.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace vw::client {
namespace {

/// Whatever changes may come so much too late.
constexpr float kStepMetres = 4.0F;
/// In one picture. Each takes some hundred instructions.
constexpr std::size_t kMostBlocks = 64;
/// In one picture. The boxes of all blocks of a tile take some ten thousand.
constexpr std::size_t kMostBoxes = 3;

constexpr auto kBlocksPerSide = static_cast<std::uint32_t>(FarMesh::kBlocksPerSide);
constexpr std::array kSides{FarSeams::Side::LowZ, FarSeams::Side::HighZ, FarSeams::Side::LowX, FarSeams::Side::HighX};

FarLandChoice::Box box_of(const PieceShape& shape, const FarMesh::Reach& reach) {
    const auto [low, high] = shape.box(reach.lowest, reach.highest);
    return {PlacedPiece::vector_of(low), PlacedPiece::vector_of(high)};
}

std::vector<FarLandChoice::Box> boxes_of(const PieceShape& shape, const FarPatch& patch) {
    constexpr auto kShare = 1.0 / static_cast<double>(kBlocksPerSide);
    std::vector<FarLandChoice::Box> boxes;
    boxes.reserve(FarMesh::kBlocks);
    for (std::uint32_t block = 0; block < FarMesh::kBlocks; ++block) {
        boxes.push_back(box_of(shape.part(block % kBlocksPerSide * kShare, block / kBlocksPerSide * kShare, kShare),
                               patch.blocks[block]));
    }
    return boxes;
}

}  // namespace

const FarLandChoice::Tiles& FarLandChoice::tiles_for(const Land& land, simd_float3 eye, float nearness) {
    walk_to(land.places.scene(), eye);
    if (land.number != land_number_) {
        take(land);
    }
    if (std::exchange(nearness_, nearness) != nearness) {
        std::ranges::for_each(tiles_, [](auto& entry) { entry.second.choice.forget(); });
    }
    look_for_tiles(eye);
    if (std::exchange(is_other_land_, false)) {
        cover(land);
    }
    auto blocks_left = kMostBlocks;
    auto boxes_left = kMostBoxes;
    for (auto& [id, tile] : tiles_) {
        if (!tile.is_in_sight) {
            continue;
        }
        const auto reach = id.level == OverviewTile::kNear ? INFINITY : FarSight::kFarMetres;
        tile.has_changed |= tile.choice.update({tile.shape, tile.patch->detail, reach},
                                               {{eye.x, eye.y, eye.z}, walked_, nearness}, blocks_left);
        if (tile.boxes.empty() && boxes_left > 0) {
            --boxes_left;
            tile.boxes = boxes_of(tile.shape, *tile.patch);
        }
    }
    join();
    return tiles_;
}

void FarLandChoice::walk_to(const Scene& scene, simd_float3 eye) {
    if (scene_ && !(*scene_ == scene)) {
        const auto moved = SceneMove::between(*scene_, scene)(avatar::Vector3{eye_.x, eye_.y, eye_.z});
        eye_ = {moved.x, moved.y, moved.z};
    }
    walked_ += double{simd_distance(std::exchange(eye_, eye), eye)};
}

void FarLandChoice::take(const Land& land) {
    const bool is_other_scene = !scene_ || !(*scene_ == land.places.scene());
    scene_ = land.places.scene();
    land_number_ = land.number;
    is_other_land_ = true;
    std::erase_if(tiles_, [&](const auto& entry) { return !land.far.patches.contains(entry.first); });
    for (const auto& [id, patch] : land.far.patches) {
        auto& tile = tiles_[id];
        const bool is_other_patch = tile.patch != patch;
        if (!is_other_patch && !is_other_scene) {
            continue;
        }
        tile.shape = land.places.shape_of(id);
        tile.shown.piece = PlacedPiece::of(tile.shape, static_cast<float>(id.cell_metres()), kSeaLevelMetres);
        tile.shown.lowest = patch->whole.lowest;
        tile.shown.height = FarLandMaker::height_of(patch->whole);
        tile.box = box_of(tile.shape, patch->whole);
        tile.boxes.clear();
        if (is_other_patch) {
            tile.patch = patch;
            tile.choice.forget();
            tile.due = 0.0;
        }
    }
}

void FarLandChoice::look_for_tiles(simd_float3 eye) {
    for (auto& [id, tile] : tiles_) {
        if (walked_ < tile.due) {
            continue;
        }
        const auto past = tile.shape.distance_from({eye.x, eye.y, eye.z}) - double{FarSight::metres_of(id.level)};
        tile.due = walked_ + std::max(std::abs(past), double{kStepMetres});
        if (std::exchange(tile.is_in_sight, past < 0.0) != tile.is_in_sight) {
            is_other_land_ = true;
            tile.has_changed = true;
        }
    }
}

FarLandChoice::Parent FarLandChoice::parent_of(const globe::PieceId& finer) {
    // A block is as large as one piece of the next finer land.
    static_assert(OverviewTile::kFar + 3 == OverviewTile::kNear &&
                  OverviewTile::kNear + 3 == globe::PieceId::kFinest && kBlocksPerSide == 1U << 3U);
    return {{.patch = finer.patch,
             .level = static_cast<std::uint8_t>(finer.level - 3),
             .column = finer.column / kBlocksPerSide,
             .row = finer.row / kBlocksPerSide},
            std::uint64_t{1} << (finer.row % kBlocksPerSide * kBlocksPerSide + finer.column % kBlocksPerSide)};
}

void FarLandChoice::cover(const Land& land) {
    std::map<globe::PieceId, std::uint64_t> covered;
    for (const auto& [id, patch] : land.near.patches) {
        const auto parent = parent_of(id);
        covered[parent.id] |= parent.bit;
    }
    for (const auto& [id, tile] : tiles_) {
        if (id.level == OverviewTile::kNear && tile.is_in_sight) {
            const auto parent = parent_of(id);
            covered[parent.id] |= parent.bit;
        }
    }
    for (auto& [id, tile] : tiles_) {
        const auto found = covered.find(id);
        const auto now = found == covered.end() ? 0 : found->second;
        if (std::exchange(tile.covered, now) != now) {
            tile.has_changed = true;
        }
    }
}

FarLandChoice::Tile* FarLandChoice::beside(const globe::PieceId& id, FarSeams::Side side) {
    auto next = id;
    switch (side) {
        case FarSeams::Side::LowZ: --next.row; break;
        case FarSeams::Side::HighZ: ++next.row; break;
        case FarSeams::Side::LowX: --next.column; break;
        case FarSeams::Side::HighX: ++next.column; break;
    }
    const auto found = tiles_.find(next);
    return found != tiles_.end() && found->second.is_in_sight ? &found->second : nullptr;
}

void FarLandChoice::join() {
    for (auto& [id, tile] : tiles_) {
        if (!tile.has_changed || !tile.is_in_sight) {
            continue;
        }
        tile.has_other_seams = true;
        for (std::size_t block = 0; block < FarMesh::kBlocks; ++block) {
            const bool is_covered = (tile.covered >> block & 1U) != 0;
            tile.shown.cells[FarSeams::place_of(block)] = is_covered ? FarSeams::Finer : tile.choice.cells()[block];
        }
    }
    const auto look_beside = [](Tile& tile, FarSeams::Side side, const Tile* other) {
        for (std::size_t i = 0; i < FarMesh::kBlocksPerSide; ++i) {
            const auto within = FarSeams::pair_at(FarSeams::opposite(side), i).within;
            tile.shown.cells[FarSeams::pair_at(side, i).beyond] = other != nullptr ? other->shown.cells[within] : FarSeams::Other;
        }
        tile.has_other_seams = true;
    };
    for (auto& [id, tile] : tiles_) {
        if (!std::exchange(tile.has_changed, false)) {
            continue;
        }
        for (const auto side : kSides) {
            auto* other = beside(id, side);
            look_beside(tile, side, other);
            if (other != nullptr) {
                look_beside(*other, FarSeams::opposite(side), tile.is_in_sight ? &tile : nullptr);
            }
        }
    }
    for (auto& [id, tile] : tiles_) {
        if (std::exchange(tile.has_other_seams, false)) {
            tile.skirts.clear();
            FarSeams::each_skirt(tile.shown.cells, [&](const FarSeams::Skirt& skirt) { tile.skirts.push_back(skirt); });
        }
    }
}

}  // namespace vw::client
