#pragma once

#include <VWNature/Planet/FewCells.hpp>
#include <VWNature/Planet/KeptPlan.hpp>
#include <VWNature/Planet/LakeLevels.hpp>
#include <VWNature/Planet/PlanSurface.hpp>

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
    Channels(const KeptPlan& plan, const LakeLevels& lakes);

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
    [[nodiscard]] std::uint32_t area(std::uint32_t cell) const { return area_names_[areas_[cell]]; }
    /// The area of the nearest cell.
    [[nodiscard]] std::uint32_t area_at(const PlanSurface::Spot& spot) const;
    /// All cells of an area.
    [[nodiscard]] std::vector<std::uint32_t> cells_of(std::uint32_t area) const;

private:
    using Cells = std::vector<std::uint32_t>;

    /// `downwards` are all cells of land, each before the one below it.
    Channels(const KeptPlan& plan, const LakeLevels& lakes, const Cells& downwards);

    [[nodiscard]] std::vector<float> levels_of(const Cells& downwards, const LakeLevels& lakes) const;
    [[nodiscard]] Cells areas_of(const Cells& downwards) const;

    const KeptPlan& plan_;
    /// How many cells the water of each comes from, with itself.
    FewCells<std::uint32_t> cells_;
    FewCells<float> levels_;
    /// For each cell which of the names. A planet has fewer areas than 65,536.
    std::vector<std::uint16_t> areas_;
    std::vector<std::uint32_t> area_names_;
};

}  // namespace vw::nature
