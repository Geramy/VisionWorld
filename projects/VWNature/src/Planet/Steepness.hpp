#pragma once

#include <VWNature/Planet/PlanSurface.hpp>
#include <VWNature/Shape/Grid.hpp>
#include <VWShared/Globe/Vector.hpp>

namespace vw::nature {

/// How steep the sides of valleys may stay. On plains the ground is soft and slides until
/// valleys are wide and flat, in mountains it is rock.
struct Steepness {
    /// Metres up for each metre across, for the points of a grid that lie in `directions`.
    [[nodiscard]] static Grid<float> lay_out(const PlanSurface& surface, const Grid<globe::Vector>& directions);
};

}  // namespace vw::nature
