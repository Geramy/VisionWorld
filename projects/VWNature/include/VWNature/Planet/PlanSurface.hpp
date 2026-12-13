#pragma once

#include <VWNature/Planet/EvenedHeights.hpp>
#include <VWNature/Planet/LakeLevels.hpp>
#include <VWNature/Planet/QuarterMetres.hpp>
#include <VWNature/Planet/KeptPlan.hpp>
#include <VWNature/Planet/SpaceNoise.hpp>
#include <VWShared/Globe/Vector.hpp>

#include <array>
#include <cstdint>
#include <vector>

namespace vw::nature {

/// The plan as ground without a gap: its cells blended, with bent coasts and with hills.
/// What running water makes of that comes afterwards.
class PlanSurface {
public:
    /// Keeps the plan, which must live as long.
    explicit PlanSurface(const KeptPlan& plan);

    /// What the plan has in a direction.
    struct Spot {
        /// Metres above the sea.
        double ground = 0.0;
        /// The level of the lake here, or 0 for the sea. Ground below it is under water.
        double still = 0.0;
        /// Which place of the plan it is; see bent().
        globe::Vector planned;
        /// The four cells between whose middles it lies. The nearest is one of them.
        std::array<std::uint32_t, 4> cells{};
    };

    [[nodiscard]] Spot spot(const globe::Vector& direction, double cell_metres) const;

    /// Metres above the sea, with everything that cells of `cell_metres` can show.
    [[nodiscard]] double height(const globe::Vector& direction, double cell_metres) const {
        return spot(direction, cell_metres).ground;
    }

    /// Which place of the plan lies in a direction. Not quite the same direction, or coasts
    /// and rivers would show the cells of the plan.
    [[nodiscard]] globe::Vector bent(const globe::Vector& direction, double cell_metres) const;
    /// The other way round, to within a few metres.
    [[nodiscard]] globe::Vector unbent(const globe::Vector& planned) const;

    [[nodiscard]] const LakeLevels& lakes() const { return lakes_; }
    [[nodiscard]] double plan_cell_metres() const { return plan_cell_metres_; }
    [[nodiscard]] const SpaceNoise& noise() const { return noise_; }

private:
    const KeptPlan& plan_;
    SpaceNoise noise_;
    double plan_cell_metres_;
    /// The heights, with the deep sea drawn closer to land, so that small islands stay.
    EvenedHeights evened_;
    LakeLevels lakes_;
    /// How much the ground rises and falls between a cell and the next.
    QuarterMetres roughness_;
};

}  // namespace vw::nature
