#include "Water.hpp"

#include "ForEach.hpp"

#include <VWNature/Land/LandNoise.hpp>

#include <algorithm>
#include <cmath>
#include <queue>
#include <utility>

namespace vw::planet_maker {
namespace {

struct Wet {
    float level = 0.0F;
    std::uint32_t cell = 0;

    /// So that the lowest comes first out of a queue.
    bool operator<(const Wet& other) const {
        return level != other.level ? level > other.level : cell > other.cell;
    }
};

/// Differs from one pair of cells to the next, or rivers on flat land would be straight.
float lure(std::uint32_t one, std::uint32_t other) {
    const auto pair = std::uint64_t{std::min(one, other)} << 32 | std::max(one, other);
    return 0.5F + static_cast<float>(nature::LandNoise::mixed(pair) >> 40) * 0x1.0p-24F;
}

/// The sea comes in from all shores, always over the lowest land next.
void flood(World& world, Water::Hollows hollows) {
    const auto cells = world.net.cells();
    std::vector<std::uint8_t> seen(cells);
    std::vector<Wet> shore;
    for (std::uint32_t cell = 0; cell < cells; ++cell) {
        if (!world.is_land(cell)) {
            seen[cell] = 1;
            const auto beside = world.net.beside(cell);
            if (std::any_of(beside.begin(), beside.end(), [&](auto other) { return world.is_land(other); })) {
                shore.push_back({0.0F, cell});
            }
        }
    }
    world.below.assign(cells, World::kNowhere);
    world.upwards.clear();
    std::priority_queue<Wet> next{{}, std::move(shore)};
    while (!next.empty()) {
        const auto [level, cell] = next.top();
        next.pop();
        if (world.is_land(cell)) {
            world.upwards.push_back(cell);
        }
        for (const auto other : world.net.beside(cell)) {
            if (seen[other] != 0) {
                continue;
            }
            seen[other] = 1;
            world.below[other] = cell;
            const auto up = std::max(world.height[other], level + 0.05F * lure(cell, other));
            if (hollows == Water::Hollows::KeepAsLakes) {
                world.lake[other] = up - world.height[other];
            } else {
                world.height[other] = up;
            }
            next.push({up, other});
        }
    }
}

/// On filled land water takes the steepest way, not the one that the flood came.
void take_steepest_ways(World& world) {
    for_each(static_cast<std::uint32_t>(world.upwards.size()), [&](std::uint32_t number) {
        const auto cell = world.upwards[number];
        auto steepest = 0.0F;
        for (const auto other : world.net.beside(cell)) {
            if (world.height[other] >= world.height[cell]) {
                continue;
            }
            const auto apart = world.net.direction_of(other) - world.net.direction_of(cell);
            const auto fall = world.height[cell] - std::max(0.0F, world.height[other]);
            const auto slope = fall / static_cast<float>(apart.length()) * (0.5F + 0.5F * lure(cell, other));
            if (slope > steepest) {
                steepest = slope;
                world.below[cell] = other;
            }
        }
    });
    std::sort(world.upwards.begin(), world.upwards.end(), [&](std::uint32_t one, std::uint32_t other) {
        const auto here = world.height[one];
        const auto there = world.height[other];
        return here != there ? here < there : one < other;
    });
}

void add_up(World& world) {
    const auto square_km = static_cast<float>(world.net.metres() * world.net.metres() / 1.0e6);
    std::fill(world.water.begin(), world.water.end(), 0.0F);
    for (auto cell = world.upwards.rbegin(); cell != world.upwards.rend(); ++cell) {
        world.water[*cell] += square_km * world.rain[*cell];
        world.water[world.below[*cell]] += world.water[*cell];
    }
}

/// Lets water run into a larger river beside it, or it would run along that for many cells
/// before they meet.
void join_rivers(World& world) {
    constexpr auto kLarger = 1.5F;
    const auto count = static_cast<std::uint32_t>(world.upwards.size());
    std::vector<std::uint32_t> order(world.net.cells());
    for (std::uint32_t number = 0; number < count; ++number) {
        order[world.upwards[number]] = number;
    }
    for_each(count, [&](std::uint32_t number) {
        const auto cell = world.upwards[number];
        const auto least = kLarger * world.water[cell];
        if (!world.is_land(world.below[cell]) || world.water[world.below[cell]] >= least) {
            return;
        }
        auto most = least;
        for (const auto other : world.net.beside(cell)) {
            if (world.is_land(other) && order[other] < number && world.water[other] >= most) {
                most = world.water[other];
                world.below[cell] = other;
            }
        }
    });
}

}  // namespace

void Water::run(World& world, Hollows hollows) {
    std::fill(world.lake.begin(), world.lake.end(), 0.0F);
    flood(world, hollows);
    if (hollows == Hollows::Fill) {
        take_steepest_ways(world);
    }
    add_up(world);
    if (hollows == Hollows::KeepAsLakes) {
        join_rivers(world);
        add_up(world);
    }
}

void Water::wear(World& world, const std::vector<float>& rise, int rounds) {
    const auto metres = static_cast<float>(world.net.metres());
    auto& height = world.height;
    for (auto round = 0; round < rounds; ++round) {
        run(world, Hollows::Fill);
        for (const auto cell : world.upwards) {
            // Solved from the mouth upwards, so that no round can dig below the next cell.
            const auto base = std::max(0.0F, height[world.below[cell]]);
            const auto pull = 34.0F * std::sqrt(world.water[cell]) / metres;
            const auto risen = height[cell] * 0.97F + rise[cell] * (1.0F / 9.0F);
            const auto steepest = base + 0.5F * metres;
            height[cell] = std::max(base + 0.02F, std::min((risen + pull * base) / (1.0F + pull), steepest));
        }
    }
}

}  // namespace vw::planet_maker
