#pragma once

#include <algorithm>
#include <cmath>

/// Only what every processor and every standard library rounds alike. Whoever uses it
/// must be compiled with -ffp-contract=off.
namespace vw::server::exact {

[[nodiscard]] inline double mix(double from, double to, double share) {
    return from + (to - from) * share;
}

/// From 0 to 1 between `from` and `to`, smooth at both ends.
[[nodiscard]] inline double step(double from, double to, double value) {
    const auto t = std::clamp((value - from) / (to - from), 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

[[nodiscard]] inline double length(double x, double z) {
    return std::sqrt(x * x + z * z);
}

}  // namespace vw::server::exact
