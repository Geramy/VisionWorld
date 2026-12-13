#include <VWNature/Planet/LakeLevels.hpp>

#include <VWNature/Shape/ExactMath.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::nature {
namespace {

/// Shallower ones are only rounding.
constexpr auto kLeastDepth = 1.0F;
/// Two cells whose water differs by more, in metres, belong to two lakes.
constexpr auto kOneLake = 1.6F;
/// The rim reaches from here, as a share of the lake's cells in a place, down to 0.
constexpr auto kRim = 0.12;
constexpr auto kRimMetres = 0.6;

std::vector<float> levels_of(const KeptPlan& plan) {
    std::vector<float> levels(plan.rings.cells());
    const auto is_lake = [&](std::uint32_t cell) {
        return plan.height[cell] > 0.0F && plan.lake[cell] >= kLeastDepth;
    };
    const auto water = [&](std::uint32_t cell) { return plan.height[cell] + plan.lake[cell]; };
    std::vector<std::uint32_t> lake;
    for (std::uint32_t start = 0; start < plan.rings.cells(); ++start) {
        if (!is_lake(start) || levels[start] > 0.0F) {
            continue;
        }
        lake.assign(1, start);
        levels[start] = water(start);
        auto level = water(start);
        for (std::size_t i = 0; i < lake.size(); ++i) {
            const auto cell = lake[i];
            level = std::min(level, water(cell));
            plan.rings.for_each_beside(cell, 1, [&](std::uint32_t other) {
                if (is_lake(other) && levels[other] <= 0.0F && std::abs(water(other) - water(cell)) < kOneLake) {
                    levels[other] = water(other);
                    lake.push_back(other);
                }
            });
        }
        for (const auto cell : lake) {
            levels[cell] = level;
        }
    }
    return levels;
}

}  // namespace

LakeLevels::LakeLevels(const KeptPlan& plan)
    : levels_(plan.rings.cells(), 0.0F, [levels = levels_of(plan)](std::uint32_t cell) { return levels[cell]; }) {}

LakeLevels::Shore LakeLevels::shore(const std::array<std::uint32_t, 4>& cells, const std::array<double, 4>& shares,
                                    double ground) const {
    auto level = 0.0;
    for (const auto cell : cells) {
        level = std::max(level, at(cell));
    }
    if (level <= 0.0) {
        return {0.0, ground};
    }
    auto share = 0.0;
    for (std::size_t i = 0; i < cells.size(); ++i) {
        share += at(cells[i]) > 0.0 ? shares[i] : 0.0;
    }
    if (share >= 2.0 * kRim) {
        return {level, ground};
    }
    // Outwards the ground rises to the rim, and beyond it goes back to what it was.
    const auto rim = std::max(ground, level + kRimMetres);
    if (share >= kRim) {
        return {level, exact::mix(rim, ground, exact::step(kRim, 2.0 * kRim, share))};
    }
    return {0.0, exact::mix(ground, rim, exact::step(0.0, kRim, share))};
}

}  // namespace vw::nature
