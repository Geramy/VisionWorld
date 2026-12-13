#pragma once

#include <VWNature/Planet/Channels.hpp>
#include <VWNature/Planet/PlanSurface.hpp>
#include <VWNature/Planet/PlanetPlan.hpp>
#include <VWNature/Planet/WindingMap.hpp>
#include <VWNature/Shape/Rivers.hpp>

#include <cstdint>
#include <vector>

namespace vw::nature {

/// Draws the channels of the planet as winding lines. Wherever somebody asks from, a channel
/// has the same course, level and width.
class ChannelCourse {
public:
    ChannelCourse(const PlanetPlan& plan, const Channels& channels, const PlanSurface& surface)
        : plan_(plan), channels_(channels), surface_(surface) {}

    /// All channels that begin in these cells or beside them, as reaches on a map. Places
    /// are metres from a corner of it.
    [[nodiscard]] std::vector<Rivers::Reach> draw(const std::vector<std::uint32_t>& cells,
                                                  const WindingMap& map, double corner_x,
                                                  double corner_z) const;

private:
    /// A river at one place of its course.
    struct Passage {
        double level = 0.0;
        double half_width = 0.0;
        /// How far each of two arms is from the middle, 0 for a river in one bed.
        double apart = 0.0;
        /// How far the river swings to the left of its course.
        double bend = 0.0;
    };

    [[nodiscard]] Passage passage(const globe::Vector& direction, double half_width, double level) const;
    /// Where a channel passes a cell: near its middle, but without the corners of the cells.
    [[nodiscard]] globe::Vector place_at(std::uint32_t cell) const;
    /// Which way and how far it goes there, until the next cell.
    [[nodiscard]] globe::Vector way_at(std::uint32_t cell) const;
    /// The way from one cell to the next, or to the sea.
    void add(std::uint32_t cell, const WindingMap& map, double corner_x, double corner_z,
             std::vector<Rivers::Reach>& reaches) const;
    const PlanetPlan& plan_;
    const Channels& channels_;
    const PlanSurface& surface_;
};

}  // namespace vw::nature
