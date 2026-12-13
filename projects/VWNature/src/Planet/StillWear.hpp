#pragma once

#include <VWNature/Shape/Grid.hpp>
#include <VWNature/Shape/Relief.hpp>

namespace vw::nature {

/// Wears land until nothing changes any more: the land wants to be as high as it was, and
/// water pulls it down to the next cell, the more the more of it comes.
struct StillWear {
    /// Makes the land low, rising from all water by the easiest ways through `resistance`.
    /// Streams that begin on it branch like trees and wind; on finished slopes they would all
    /// run side by side.
    static void find_ways(Relief& relief, const Grid<float>& resistance);

    /// What the water finds, in cells as large as those of the relief or 2, 4 and so on times
    /// as small.
    struct Land {
        /// How high it was.
        const Grid<float>& ground;
        /// Metres up for each metre across. Steeper ground slides down.
        const Grid<float>& steepest;
        /// Water digs no deeper.
        const Grid<float>& lowest;
    };
    /// One step towards that, with `speed` as the share of it.
    static void wear(Relief& relief, const Land& land, float speed);

    /// Begins with valleys that were found with cells twice as large.
    static void take_over(const Relief& coarse, Relief& fine);
};

}  // namespace vw::nature
