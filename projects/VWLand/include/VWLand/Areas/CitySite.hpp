#pragma once

#include <VWLand/Areas/CityGround.hpp>
#include <VWShared/Land/CityPlace.hpp>
#include <VWShared/Things/CityFrame.hpp>

namespace vw::land {

/// A claimed square of the planet, with what belongs to whom on it.
struct CitySite {
    explicit CitySite(const CityPlace& city) : place(city), frame(city) {}

    /// Null outside the city.
    [[nodiscard]] const LandArea* area_at(const wire::WorldPosition& position) const {
        const auto tile = frame.tile_under(position);
        return tile ? ground.at(*tile) : nullptr;
    }

    CityPlace place;
    things::CityFrame frame;
    CityGround ground;
};

}  // namespace vw::land
