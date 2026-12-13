#pragma once

#include <VWClient/Land/FarLand.hpp>
#include <VWClientCore/Map/LandSurvey.hpp>

#include <memory>

namespace vw::client {

/// Prepares tiles of far land for drawing. Keeps those that did not change.
class FarLandMaker {
public:
    explicit FarLandMaker(id<MTLDevice> device) : device_(device) {}

    [[nodiscard]] std::shared_ptr<const FarLand> make(const LandSurvey::Tiles& tiles);

private:
    [[nodiscard]] std::shared_ptr<const FarPatch> make_patch(const OverviewTile& tile) const;

    id<MTLDevice> device_;
    std::shared_ptr<const FarLand> made_ = std::make_shared<FarLand>();
};

}  // namespace vw::client
