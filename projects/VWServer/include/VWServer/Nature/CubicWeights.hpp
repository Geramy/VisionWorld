#pragma once

#include <array>

namespace vw::server {

/// How much each of four values in a row counts between the second and the third.
/// Never overshoots, and has neither edges nor corners.
struct CubicWeights {
    [[nodiscard]] static CubicWeights at(double share) {
        const auto t = share;
        const auto u = 1.0 - t;
        return {{u * u * u / 6.0, (3.0 * t * t * t - 6.0 * t * t + 4.0) / 6.0,
                 (3.0 * u * u * u - 6.0 * u * u + 4.0) / 6.0, t * t * t / 6.0},
                {-0.5 * u * u, 1.5 * t * t - 2.0 * t, -1.5 * u * u + 2.0 * u, 0.5 * t * t}};
    }

    std::array<double, 4> values;
    /// The same for how fast the value grows.
    std::array<double, 4> slopes;
};

}  // namespace vw::server
