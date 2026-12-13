#pragma once

#include "AreaBorder.hpp"

#include <VWNature/Planet/Catchment.hpp>
#include <VWNature/Planet/ChannelCourse.hpp>
#include <VWNature/Planet/Channels.hpp>
#include <VWNature/Planet/PlanSurface.hpp>
#include <VWNature/Planet/PlanetPlan.hpp>
#include <VWNature/Planet/WindingMap.hpp>
#include <VWNature/Shape/Drainage.hpp>
#include <VWNature/Shape/Grid.hpp>
#include <VWNature/Shape/Relief.hpp>
#include <VWNature/Shape/Rivers.hpp>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace vw::nature {

/// Lets water run over an area until its valleys are as deep as they would stay.
class CatchmentMaker {
public:
    CatchmentMaker(const PlanetPlan& plan, const Channels& channels, const PlanSurface& surface,
                   std::uint32_t area, double cell_metres);

    /// Empty when `should_stop` became true meanwhile.
    [[nodiscard]] std::optional<Relief> make(const std::atomic<bool>& should_stop);

    [[nodiscard]] const WindingMap& map() const { return map_; }
    /// Lays beaches and leaves the ground at the border as it was. Returns how much higher it
    /// now is than the plan has it.
    [[nodiscard]] Grid<float> settle(Relief& relief) const;
    /// The channels and all streams that flow into them on the settled ground.
    [[nodiscard]] std::vector<Rivers::Reach> rivers(const Relief& relief, const Drainage& drainage) const;

private:
    [[nodiscard]] const globe::Vector& direction_at(std::size_t x, std::size_t z) const {
        return directions_[directions_.index(x, z)];
    }
    void lay_out();
    /// The other side of a border knows nothing of what is worn away here. Between them stays a
    /// ridge, as steep as the valleys around it.
    void keep_ridges();
    /// Small hills for the water to find its way around.
    void add_humps();
    void set_channels(Relief& relief) const;
    [[nodiscard]] Relief relief_of(std::size_t stride) const;

    const PlanetPlan& plan_;
    const Channels& channels_;
    const PlanSurface& surface_;
    std::uint32_t area_;
    double cell_metres_;
    std::vector<std::uint32_t> cells_;
    WindingMap map_;
    double corner_x_ = 0.0;
    double corner_z_ = 0.0;
    std::size_t side_ = 0;
    std::vector<Rivers::Reach> courses_;
    Grid<globe::Vector> directions_;
    std::optional<AreaBorder> border_;
    Grid<float> steepest_;
    /// The level of the sea or a lake; ground below it is under water.
    Grid<float> still_;
    /// The ground of the plan, and the same with valleys drawn to the channels.
    Grid<float> planned_;
    Grid<float> ground_;
    /// What the water begins with, and how low it may dig.
    Grid<float> worn_ground_;
    Grid<float> lowest_;
};

}  // namespace vw::nature
