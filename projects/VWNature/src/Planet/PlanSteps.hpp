#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

/// Into which whole numbers the plan of the planet is rounded. Reading gives the same
/// values everywhere; writing happens once.
namespace vw::nature::plan_steps {

/// Up to here a quarter of a metre counts.
constexpr auto kLow = 64.0;

/// 0 and less for the sea, above 0 for land.
[[nodiscard]] inline std::int32_t of_height(double metres) {
    if (metres > 0.0) {
        const auto steps = metres <= kLow ? metres * 4.0 : kLow * 3.0 + metres;
        return std::max(1, static_cast<std::int32_t>(std::lround(steps)));
    }
    const auto depth = -metres;
    const auto steps = depth <= kLow ? depth / 2.0 : kLow / 2.0 + (depth - kLow) / 8.0;
    return -static_cast<std::int32_t>(std::lround(steps));
}
[[nodiscard]] inline double height(std::int32_t steps) {
    const auto value = static_cast<double>(steps);
    if (steps > 0) {
        return value <= kLow * 4.0 ? value / 4.0 : value - kLow * 3.0;
    }
    return value >= -kLow / 2.0 ? value * 2.0 - 0.25 : (value + kLow / 2.0) * 8.0 - kLow;
}

/// Amounts of water: each step is an eighth of doubling, from `least` on. 0 is none.
[[nodiscard]] inline std::int32_t of_amount(double amount, double least) {
    // Half a step, the sixteenth root of 2.
    const auto half_step = std::sqrt(std::sqrt(std::sqrt(std::sqrt(2.0))));
    auto steps = 0;
    for (auto border = least / half_step; amount >= border; border *= half_step * half_step) {
        ++steps;
    }
    return steps;
}
[[nodiscard]] inline double amount(std::int32_t steps, double least) {
    if (steps <= 0) {
        return 0.0;
    }
    const auto half = std::sqrt(2.0);
    const auto quarter = std::sqrt(half);
    const auto eighth = std::sqrt(quarter);
    const auto parts = static_cast<std::uint32_t>(steps - 1);
    auto value = least * static_cast<double>(std::uint64_t{1} << (parts / 8U));
    value *= (parts & 4U) != 0 ? half : 1.0;
    value *= (parts & 2U) != 0 ? quarter : 1.0;
    value *= (parts & 1U) != 0 ? eighth : 1.0;
    return value;
}

constexpr auto kLeastRain = 0.02;
constexpr auto kLeastRiver = 0.9;

}  // namespace vw::nature::plan_steps
