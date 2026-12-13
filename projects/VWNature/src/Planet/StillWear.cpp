#include "StillWear.hpp"

#include <VWNature/Shape/Drainage.hpp>
#include <VWNature/Shape/Neighbours.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <queue>

namespace vw::nature {
namespace {

constexpr auto kDig = 0.6F;
constexpr auto kLeastFall = 0.002F;
/// The root of the square metres whose water seeps away before it digs.
constexpr auto kSeeps = 50.0F;
/// Square metres. With less water, rain splashes slopes smooth.
constexpr auto kSplash = 40'000.0F;

struct Reached {
    /// So that the lowest comes first out of a queue, and the order is the same everywhere.
    bool operator<(const Reached& other) const {
        return height != other.height ? height > other.height : cell > other.cell;
    }

    float height;
    std::uint32_t cell;
};

void smooth(Relief& relief, const Drainage& drainage) {
    const auto before = relief.heights;
    const auto side = before.side();
    for (const auto cell : drainage.upwards()) {
        const std::array<std::size_t, 4> around{cell - 1, cell + 1, cell - side, cell + side};
        auto sum = 0.0F;
        auto count = 0.0F;
        for (const auto other : around) {
            if (relief.is_sea[other] == 0) {
                sum += before[other];
                count += 1.0F;
            }
        }
        if (count > 0.0F) {
            const auto share = 0.5F * kSplash / (kSplash + drainage.water(cell));
            relief.heights[cell] += share * (sum / count - before[cell]);
        }
    }
}

}  // namespace

void StillWear::find_ways(Relief& relief, const Grid<float>& resistance) {
    // Metres up for each metre through land of resistance 1. More than rivers fall on their
    // way, or water would run along a river instead of into it.
    const auto rise = 0.03F * static_cast<float>(relief.cell_metres);
    const Neighbours neighbours{relief.heights.side()};
    std::priority_queue<Reached> next;
    for (std::uint32_t cell = 0; cell < relief.heights.size(); ++cell) {
        if (relief.takes_water(cell)) {
            next.push({relief.still[cell], cell});
        } else if (relief.is_sea[cell] == 0) {
            relief.heights[cell] = Relief::kWall;
        }
    }
    while (!next.empty()) {
        const auto [height, cell] = next.top();
        next.pop();
        const auto x = cell % relief.heights.side();
        const auto z = cell / relief.heights.side();
        if (height > relief.level(cell) || x == 0 || z == 0 || x + 1 == relief.heights.side() ||
            z + 1 == relief.heights.side()) {
            continue;
        }
        for (std::size_t way = 0; way < Neighbours::kCount; ++way) {
            const auto other = neighbours.of(cell, way);
            const auto up = height + rise * neighbours.distance(cell, other) * resistance[other];
            if (relief.is_sea[other] == 0 && up < relief.heights[other]) {
                relief.heights[other] = up;
                next.push({up, other});
            }
        }
    }
    // What no water can leave lies behind walls on all sides. It stays as it was.
    for (std::size_t cell = 0; cell < relief.heights.size(); ++cell) {
        if (relief.is_sea[cell] == 0 && relief.heights[cell] >= Relief::kWall) {
            relief.is_sea[cell] = 1;
            relief.still[cell] = Relief::kWall;
        }
    }
}

void StillWear::wear(Relief& relief, const Land& land, float speed) {
    const Drainage drainage{relief};
    const auto side = relief.heights.side();
    const Neighbours neighbours{side};
    const auto stride = (land.ground.side() - 1) / (side - 1);
    const auto cell_metres = static_cast<float>(relief.cell_metres);
    // From the water upwards, so that each cell knows the new height below it.
    for (const auto cell : drainage.upwards()) {
        const auto below = drainage.below(cell);
        const auto level = relief.level(below);
        const auto metres = cell_metres * neighbours.distance(cell, below);
        const auto here = land.ground.index(cell % side * stride, cell / side * stride);
        const auto wanted = land.ground[here];
        const auto pull = kDig * std::max(0.0F, std::sqrt(drainage.water(cell)) - kSeeps) / metres;
        const auto worn = (relief.heights[cell] + speed * (wanted + pull * level)) / (1.0F + speed * (1.0F + pull));
        relief.heights[cell] =
            std::max(std::clamp(worn, level + kLeastFall, level + land.steepest[here] * metres), land.lowest[here]);
    }
    smooth(relief, drainage);
}

void StillWear::take_over(const Relief& coarse, Relief& fine) {
    const auto side = fine.heights.side();
    for (std::size_t cell = 0; cell < fine.heights.size(); ++cell) {
        if (fine.is_sea[cell] != 0) {
            continue;
        }
        const auto x = cell % side;
        const auto z = cell / side;
        const auto from = coarse.heights.index(x / 2, z / 2);
        const auto right = x % 2;
        const auto up = z % 2 * coarse.heights.side();
        auto sum = 0.0F;
        auto count = 0.0F;
        for (const auto other : {from, from + right, from + up, from + right + up}) {
            if (coarse.level(other) < Relief::kWall) {
                sum += coarse.level(other);
                count += 1.0F;
            }
        }
        if (count > 0.0F) {
            fine.heights[cell] = sum / count;
        }
    }
}

}  // namespace vw::nature
