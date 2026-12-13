#pragma once

#include <VWNature/Planet/ChannelCourse.hpp>
#include <VWNature/Planet/Channels.hpp>
#include <VWNature/Planet/PlanSurface.hpp>
#include <VWNature/Planet/PlanetPlan.hpp>
#include <VWNature/Planet/WindingMap.hpp>
#include <VWNature/Shape/Grid.hpp>
#include <VWNature/Shape/Rivers.hpp>

#include <atomic>
#include <cstdint>
#include <memory>
#include <optional>

namespace vw::nature {

/// What running water made of one area of the plan, see Channels: its valleys, its streams
/// and the rivers that come through. At its border, along the ridges, it leaves the ground of
/// the plan as it was, so that neighbours meet without knowing each other.
class Catchment {
public:
    static constexpr double kCellMetres = 32.0;

    /// Null when `should_stop` became true meanwhile. Takes a few seconds. Larger cells give other
    /// land, much sooner.
    [[nodiscard]] static std::shared_ptr<const Catchment> make(const PlanetPlan& plan, const Channels& channels,
                                                               const PlanSurface& surface, std::uint32_t area,
                                                               double cell_metres,
                                                               const std::atomic<bool>& should_stop);

    /// The ground of the plan there, worn and with the beds of rivers.
    [[nodiscard]] double height(const globe::Vector& direction, const PlanSurface::Spot& spot) const;

    /// The surface of a river or lake; see Rivers::level_at.
    [[nodiscard]] std::optional<double> water(const globe::Vector& direction, const PlanSurface::Spot& spot,
                                              double beyond, double narrowest) const;

    [[nodiscard]] std::size_t bytes() const { return change_.size() * sizeof(float) + rivers_.bytes(); }

private:
    Catchment(const WindingMap& map, double cell_metres, Grid<float> change, Rivers rivers)
        : map_(map), cell_metres_(cell_metres), change_(std::move(change)), rivers_(std::move(rivers)) {}

    WindingMap map_;
    double cell_metres_;
    /// Metres that the ground lies higher than in the plan.
    Grid<float> change_;
    Rivers rivers_;
};

}  // namespace vw::nature
