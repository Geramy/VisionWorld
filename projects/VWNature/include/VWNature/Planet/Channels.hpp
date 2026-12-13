#pragma once

#include <VWNature/Planet/LakeLevels.hpp>
#include <VWNature/Planet/PlanSurface.hpp>
#include <VWNature/Planet/PlanetPlan.hpp>

#include <cstdint>
#include <optional>
#include <vector>

namespace vw::nature {

/// How water runs over the whole planet, from cell to cell of the plan. Cells that much
/// water comes through are channels. All land whose water reaches the same stretch of a
/// channel is one area, so water crosses the border of an area only in channels.
class Channels {
public:
    /// The land of so many cells makes a channel, 80 square kilometres.
    static constexpr std::uint32_t kLeastCells = 16;
    /// No area has this number.
    static constexpr std::uint32_t kNoArea = 0xFFFF'FFFFU;

    /// Keeps the plan, which must live as long.
    Channels(const PlanetPlan& plan, const LakeLevels& lakes);

    [[nodiscard]] bool is_land(std::uint32_t cell) const { return plan_.height[cell] > 0.0F; }
    [[nodiscard]] bool is_channel(std::uint32_t cell) const {
        return is_land(cell) && (cells_[cell] >= kLeastCells || plan_.river[cell] > 0.0F);
    }
    [[nodiscard]] std::uint32_t below(std::uint32_t cell) const { return plan_.below[cell]; }
    /// The channel that brings the most water to a channel. Empty where it begins.
    [[nodiscard]] std::optional<std::uint32_t> above(std::uint32_t cell) const;

    /// Metres above the sea, of the water, which lies a little below the land around it. Never
    /// lower than further down.
    [[nodiscard]] double level(std::uint32_t cell) const { return static_cast<double>(levels_[cell]); }
    /// Cubic kilometres a year.
    [[nodiscard]] double water(std::uint32_t cell) const;

    /// Half the width of a river in metres, from cubic kilometres a year.
    [[nodiscard]] static double half_width(double water);

    /// The area of a cell of land. Cells of the sea beside land belong to an area too.
    [[nodiscard]] std::uint32_t area(std::uint32_t cell) const { return areas_[cell]; }
    /// The area of the nearest cell.
    [[nodiscard]] std::uint32_t area_at(const PlanSurface::Spot& spot) const;
    /// All cells of an area.
    [[nodiscard]] std::vector<std::uint32_t> cells_of(std::uint32_t area) const;

private:
    void add_up(const std::vector<std::uint32_t>& downwards, const LakeLevels& lakes);
    void part(const std::vector<std::uint32_t>& downwards);

    const PlanetPlan& plan_;
    std::vector<std::uint32_t> cells_;
    std::vector<float> levels_;
    std::vector<std::uint32_t> areas_;
};

}  // namespace vw::nature
