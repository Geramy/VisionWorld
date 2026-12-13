#pragma once

#include <VWShared/Land/Tile.hpp>
#include <VWShared/Things/Thing.hpp>

namespace vw::things {

/// The box along the axes of the city around a thing, in metres. It is never smaller than
/// the thing.
struct Footprint {
    [[nodiscard]] static Footprint of(const ThingForm& form, const ThingPose& pose);

    /// False when some of it reaches over the edge of the city.
    [[nodiscard]] bool is_inside_city() const;

    /// The tiles under it reach from the first of these to the last. What only touches a
    /// border does not reach over it. It must be inside the city.
    [[nodiscard]] land::Tile low_tile() const;
    [[nodiscard]] land::Tile high_tile() const;

    avatar::Vector3 low;
    avatar::Vector3 high;
};

}  // namespace vw::things
