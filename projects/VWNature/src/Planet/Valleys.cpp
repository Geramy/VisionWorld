#include "Valleys.hpp"

#include <VWNature/Shape/ExactMath.hpp>
#include <VWNature/Shape/Relief.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace vw::nature {
namespace {

/// How far over the water the floor of a valley lies.
constexpr auto kFloor = 1.0;
constexpr auto kNarrowest = 220.0;
constexpr auto kWidest = 1'100.0;
/// Metres up for each metre away from a river, at least, or streams would run beside it.
constexpr auto kLeastSlope = 0.004;
constexpr auto kLeastFloor = 0.3;

/// How far it is from a river to land that lies `rise` metres above it.
double valley_width(double rise, double steepest) {
    return std::clamp(rise / (0.7 * steepest), kNarrowest, kWidest);
}

/// Calls `act` with each cell around a reach, how far from the water it lies, and the level.
template <typename Act>
void for_each_near(const Grid<float>& ground, double cell_metres, const Rivers::Reach& reach, const Act& act) {
    const auto last = static_cast<double>(ground.side() - 1);
    const auto cell_of = [&](double metres) {
        return static_cast<std::size_t>(std::clamp(std::floor(metres / cell_metres), 0.0, last));
    };
    const auto around = kWidest + double{std::max(reach.half_width, reach.next_half_width)};
    const auto [left, right] = std::minmax({double{reach.x}, double{reach.next_x}});
    const auto [near, far] = std::minmax({double{reach.z}, double{reach.next_z}});
    const auto way_x = double{reach.next_x} - double{reach.x};
    const auto way_z = double{reach.next_z} - double{reach.z};
    const auto squared = std::max(1.0e-6, way_x * way_x + way_z * way_z);
    for (auto z = cell_of(near - around); z <= cell_of(far + around); ++z) {
        for (auto x = cell_of(left - around); x <= cell_of(right + around); ++x) {
            const auto from_x = static_cast<double>(x) * cell_metres - double{reach.x};
            const auto from_z = static_cast<double>(z) * cell_metres - double{reach.z};
            const auto along = std::clamp((from_x * way_x + from_z * way_z) / squared, 0.0, 1.0);
            const auto away = exact::length(from_x - along * way_x, from_z - along * way_z);
            const auto wide = exact::mix(double{reach.half_width}, double{reach.next_half_width}, along);
            act(ground.index(x, z), std::max(0.0, away - wide),
                exact::mix(double{reach.level}, double{reach.next_level}, along));
        }
    }
}

}  // namespace

Grid<float> Valleys::draw(const Grid<float>& ground, const Grid<float>& still,
                          const Grid<float>& steepest, double cell_metres,
                          const std::vector<Rivers::Reach>& channels) {
    auto drawn = ground;
    auto raised = ground;
    for (const auto& reach : channels) {
        for_each_near(ground, cell_metres, reach, [&](std::size_t cell, double away, double level) {
            if (ground[cell] <= still[cell] || ground[cell] >= Relief::kWall) {
                return;
            }
            const auto floor = level + kFloor;
            const auto rise = double{ground[cell]} - floor;
            if (rise > 0.0) {
                const auto height = floor + rise * exact::step(0.0, valley_width(rise, double{steepest[cell]}), away);
                drawn[cell] = std::min(drawn[cell], static_cast<float>(height));
            }
            const auto least = level + kLeastFloor + kLeastSlope * away;
            if (double{ground[cell]} < least) {
                const auto keeps = exact::step(0.5 * kWidest, kWidest, away);
                raised[cell] = std::max(raised[cell], static_cast<float>(exact::mix(least, double{ground[cell]}, keeps)));
            }
        });
    }
    for (std::size_t cell = 0; cell < ground.size(); ++cell) {
        drawn[cell] = raised[cell] > ground[cell] ? raised[cell] : drawn[cell];
    }
    return drawn;
}

}  // namespace vw::nature
