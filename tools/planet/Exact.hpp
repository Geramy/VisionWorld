#pragma once

#include <VWNature/Shape/ExactMath.hpp>

#include <cmath>

/// More of what every machine rounds alike, for making the planet.
namespace vw::planet_maker {

using nature::exact::mix;
using nature::exact::step;

/// 2 to the power of -(x * x): 1 at 0, one half at 1, and soon next to nothing.
[[nodiscard]] inline double bell(double x) {
    const auto power = -x * x;
    if (power < -60.0) {
        return 0.0;
    }
    const auto whole = std::floor(power);
    const auto rest = (power - whole) * 0.6931471805599453;
    auto sum = 1.0;
    for (auto last = 18.0; last > 0.0; last -= 1.0) {
        sum = 1.0 + rest / last * sum;
    }
    for (auto i = whole; i < 0.0; i += 1.0) {
        sum *= 0.5;
    }
    return sum;
}

}  // namespace vw::planet_maker
