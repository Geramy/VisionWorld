#pragma once

#include "Scene.hpp"

#include <array>
#include <cstdint>
#include <vector>

namespace vw::bench {

/// A square of land of 32 x 32 cells as a mesh, for engines that want one.
struct Ground {
    globe::Place origin;
    /// Metres from the origin, in the axes of the planet.
    std::vector<std::array<float, 3>> corners;
    /// Against the clock from above.
    std::vector<std::uint32_t> triangles;

    /// Everything that a scene can reach.
    [[nodiscard]] static std::vector<Ground> pieces_around(const Scene& scene);
};

}  // namespace vw::bench
