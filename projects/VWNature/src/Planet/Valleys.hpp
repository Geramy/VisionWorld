#pragma once

#include <VWNature/Shape/Grid.hpp>
#include <VWNature/Shape/Rivers.hpp>

#include <vector>

namespace vw::nature {

/// Draws the ground of the plan down to the channels, as the plan is too coarse for valleys.
struct Valleys {
    /// `ground` in cells of `cell_metres`, Relief::kWall where nobody asks. Below `still` it is
    /// the bed of the sea or of a lake.
    /// `steepest` tells how steep the sides may be. The places of the channels are metres from its first cell.
    [[nodiscard]] static Grid<float> draw(const Grid<float>& ground, const Grid<float>& still,
                                          const Grid<float>& steepest, double cell_metres,
                                          const std::vector<Rivers::Reach>& channels);
};

}  // namespace vw::nature
