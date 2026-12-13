#pragma once

#include <VWNature/Planet/PlanFile.hpp>
#include <VWNature/Planet/PlanSurface.hpp>
#include <VWShared/Globe/PieceId.hpp>

#include <cstddef>
#include <span>
#include <vector>

namespace vw::nature {

/// The land of the planet at any place and of any size, from its plan. A place is known by
/// its direction from the centre and by nothing else, so the land has no seams. Never
/// changes, so many threads may ask at once.
///
/// This is the land as far as the plan knows it, for looking at it from afar. Where people
/// walk, PlanetGround has rivers and beaches too.
class Planet {
public:
    /// The bytes of a PlanFile. Throws std::runtime_error if they are none.
    explicit Planet(std::span<const std::byte> plan_file);

    Planet(const Planet&) = delete;
    Planet& operator=(const Planet&) = delete;

    [[nodiscard]] const PlanFile::Mark& mark() const { return mark_; }
    [[nodiscard]] const PlanetPlan& plan() const { return plan_; }

    [[nodiscard]] const PlanSurface& surface() const { return surface_; }

    /// Metres above the level of the sea, with everything that cells of `cell_metres` can
    /// show. Below 0 is sea; larger cells move a coast by less than their size. The direction
    /// has length 1.
    [[nodiscard]] double height(const globe::Vector& direction, double cell_metres) const;

    /// Of all corners of the cells of a piece, row after row: the same as height() gives.
    [[nodiscard]] std::vector<float> heights(const globe::PieceId& piece) const;

    /// Degrees on the ground.
    [[nodiscard]] double warmth(const globe::Vector& direction) const;
    /// Metres a year.
    [[nodiscard]] double rain(const globe::Vector& direction) const;

private:
    PlanFile::Mark mark_;
    PlanetPlan plan_;
    PlanSurface surface_;
};

}  // namespace vw::nature
