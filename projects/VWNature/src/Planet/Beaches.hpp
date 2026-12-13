#pragma once

#include <VWNature/Shape/Grid.hpp>

namespace vw::nature {

/// Lays sand along the sea: wide in bays, where waves bring it, and none on headlands and
/// below steep land, where they take it away.
struct Beaches {
    /// `ground` in metres above the sea, in cells of `cell_metres`, Relief::kWall where nobody
    /// asks.
    static void lay(Grid<float>& ground, double cell_metres);
};

}  // namespace vw::nature
