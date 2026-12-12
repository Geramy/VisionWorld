#pragma once

#include <VWShared/Land/CityPlan.hpp>
#include <VWShared/Land/TileSet.hpp>

namespace vw::client {

/// Where the areas of a city lie.
class PlanTiles {
public:
    [[nodiscard]] static land::TileSet of(const land::CityPlan& city, AreaId area);
};

}  // namespace vw::client
