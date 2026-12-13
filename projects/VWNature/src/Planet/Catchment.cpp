#include <VWNature/Planet/Catchment.hpp>

#include "CatchmentMaker.hpp"

#include <VWNature/Shape/CubicWeights.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

namespace vw::nature {

std::shared_ptr<const Catchment> Catchment::make(const PlanetPlan& plan, const Channels& channels,
                                                 const PlanSurface& surface, std::uint32_t area, double cell_metres,
                                                 const std::atomic<bool>& should_stop) {
    CatchmentMaker maker{plan, channels, surface, area, cell_metres};
    auto relief = maker.make(should_stop);
    if (!relief) {
        return nullptr;
    }
    auto change = maker.settle(*relief);
    const Drainage drainage{*relief};
    return std::shared_ptr<const Catchment>{
        new Catchment{maker.map(), cell_metres, std::move(change), Rivers{*relief, maker.rivers(*relief, drainage)}}};
}

double Catchment::height(const globe::Vector& direction, const PlanSurface::Spot& spot) const {
    const auto place = map_.place_of(direction);
    const auto across = (place.x - rivers_.corner_x()) / cell_metres_;
    const auto along = (place.z - rivers_.corner_z()) / cell_metres_;
    const auto left = std::floor(across);
    const auto near = std::floor(along);
    const auto end = static_cast<double>(change_.side()) - 3.0;
    if (left < 1.0 || near < 1.0 || left > end || near > end) {
        return spot.ground;
    }
    const auto columns = CubicWeights::at(across - left);
    const auto rows = CubicWeights::at(along - near);
    auto change = 0.0;
    for (std::size_t j = 0; j < 4; ++j) {
        const auto first = change_.index(static_cast<std::size_t>(left) - 1, static_cast<std::size_t>(near) - 1 + j);
        for (std::size_t i = 0; i < 4; ++i) {
            change += rows.values[j] * columns.values[i] * double{change_[first + i]};
        }
    }
    const auto worn = spot.ground + change;
    const auto cut = rivers_.cut(place.x, place.z, worn);
    // No banks in the sea and in lakes.
    return worn > spot.still ? cut : std::min(worn, cut);
}

std::optional<double> Catchment::water(const globe::Vector& direction, const PlanSurface::Spot& spot, double beyond,
                                       double narrowest) const {
    if (spot.still > 0.0) {
        return spot.still;
    }
    const auto place = map_.place_of(direction);
    return rivers_.level_at(place.x, place.z, beyond, narrowest);
}

}  // namespace vw::nature
