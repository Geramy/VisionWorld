#pragma once

#include <VWNature/Planet/SpaceNoise.hpp>
#include <VWNature/Shape/Grid.hpp>
#include <VWShared/Globe/Vector.hpp>

#include <cstddef>

namespace vw::nature {

/// How hard it is for a stream to find its way through the ground, around 1.
struct Resistance {
    /// For every so many points of a grid that lie in `directions`, as `stride` says.
    [[nodiscard]] static Grid<float> lay_out(const SpaceNoise& noise, const Grid<globe::Vector>& directions,
                                             std::size_t stride);
};

}  // namespace vw::nature
