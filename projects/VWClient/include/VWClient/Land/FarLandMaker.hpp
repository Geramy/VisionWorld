#pragma once

#include <VWClient/Land/FarLand.hpp>
#include <VWClientCore/Map/LandSurvey.hpp>

#include <algorithm>
#include <memory>

namespace vw::client {

/// Prepares tiles of far land for drawing. Keeps those that did not change.
class FarLandMaker {
public:
    explicit FarLandMaker(id<MTLDevice> device) : device_(device) {}

    [[nodiscard]] std::shared_ptr<const FarLand> make(const LandSurvey::Tiles& tiles);

    /// From the lowest to the highest place of a tile, as its picture counts it.
    [[nodiscard]] static float height_of(const FarMesh::Reach& reach) {
        return std::max(reach.highest - reach.lowest, 1.0F);
    }

private:
    [[nodiscard]] id<MTLTexture> make_ground(const OverviewTile& tile, const FarMesh::Reach& reach) const;
    [[nodiscard]] std::shared_ptr<const FarPatch> make_patch(const OverviewTile& tile) const;

    id<MTLDevice> device_;
    std::shared_ptr<const FarLand> made_ = std::make_shared<FarLand>();
};

}  // namespace vw::client
