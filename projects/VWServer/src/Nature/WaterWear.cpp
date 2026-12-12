#include <VWServer/Nature/WaterWear.hpp>

#include <VWServer/Nature/Drainage.hpp>
#include <VWServer/Nature/Neighbours.hpp>

#include <algorithm>
#include <cmath>

namespace vw::server {
namespace {

/// Steeper ground slides down, whatever the water does.
constexpr auto kSteepest = 0.85F;
/// Never level, so that no hollows form.
constexpr auto kLeastFall = 0.001F;

}  // namespace

void WaterWear::wear(Relief& relief, int steps, float time) {
    for (auto i = 0; i < steps; ++i) {
        one_step(relief, time);
    }
}

/// From the sea upwards, so that each cell knows the new height below it. That keeps
/// any length of step stable (Braun and Willett, 2013).
void WaterWear::one_step(Relief& relief, float time) {
    const Drainage drainage{relief};
    const Neighbours neighbours{relief.heights.side()};
    const auto cell_metres = static_cast<float>(relief.cell_metres);
    for (const auto cell : drainage.upwards()) {
        const auto below = drainage.below(cell);
        const auto level = relief.level(below);
        const auto metres = cell_metres * neighbours.distance(cell, below);
        const auto pull =
            time * relief.softness[cell] * std::sqrt(drainage.water(cell)) / metres;
        const auto worn =
            (relief.heights[cell] + time * relief.rise[cell] + pull * level) / (1.0F + pull);
        relief.heights[cell] = std::clamp(worn, level + kLeastFall, level + kSteepest * metres);
    }
}

}  // namespace vw::server
