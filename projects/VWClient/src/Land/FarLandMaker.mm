#include <VWClient/Land/FarLandMaker.hpp>

#include <VWClient/Render/Upload.hpp>
#include <VWClientCore/Land/WaterMesh.hpp>

#include <algorithm>

namespace vw::client {

std::shared_ptr<const FarLand> FarLandMaker::make(const LandSurvey::Tiles& tiles) {
    auto land = std::make_shared<FarLand>();
    for (const auto& [id, tile] : tiles) {
        const auto before = made_->patches.find(id);
        const bool is_same =
            before != made_->patches.end() && before->second->version == tile->version();
        land->patches.emplace(id, is_same ? before->second : make_patch(*tile));
    }
    made_ = land;
    return land;
}

std::shared_ptr<const FarPatch> FarLandMaker::make_patch(const OverviewTile& tile) const {
    const WaterMesh water{tile};
    const auto blocks = FarMesh::reaches(tile);
    return std::make_shared<const FarPatch>(
        FarPatch{tile.version(), upload(device_, FarMesh::points(tile), @"Far land: points"), blocks,
                 {std::ranges::min(blocks, {}, &FarMesh::Reach::lowest).lowest,
                  std::ranges::max(blocks, {}, &FarMesh::Reach::highest).highest},
                 FarDetail::of(tile),
                 upload(device_, water.points(), @"Far land: water"), water.starts()});
}

}  // namespace vw::client
