#include "Mouths.hpp"

#include "Exact.hpp"
#include "ForEach.hpp"

#include <VWNature/Planet/Turns.hpp>
#include <VWShared/Globe/Ball.hpp>

#include <algorithm>
#include <cmath>

namespace vw::planet_maker {
namespace {

using globe::Ball;
using globe::Vector;
using nature::turns::cosine;
using nature::turns::sine;

/// Millions of cubic metres a year that make a river great.
constexpr auto kGreat = 14'000.0F;
constexpr auto kTurn = 6.283185307179586;

/// One mouth, with the ways to the sea and along the shore.
struct Delta {
    std::uint32_t cell = 0;
    Vector middle;
    Vector out;
    Vector along;
    double metres = 0.0;

    [[nodiscard]] Vector at(double out_metres, double along_metres) const {
        const auto way = out * out_metres + along * along_metres;
        return (middle + way * (1.0 / Ball::kRadiusMetres)).normalized();
    }
};

/// Looks around in a spiral. False if there is no sea on any side more than on another.
bool find_sea(const World& world, Delta& delta) {
    constexpr auto kLooks = 160;
    constexpr auto kGoldenTurn = 0.38196601125010515;
    const auto east = Vector{delta.middle.z, 1.0e-12, -delta.middle.x}.normalized();
    const auto north = delta.middle.cross(east);
    Vector sum;
    for (auto i = 0; i < kLooks; ++i) {
        const auto turn = i * kGoldenTurn - std::floor(i * kGoldenTurn);
        const auto away = delta.metres * std::sqrt((i + 0.5) / kLooks) / Ball::kRadiusMetres;
        const auto way = east * cosine(turn) + north * sine(turn);
        if (!world.is_land(world.net.cell_at(delta.middle + way * away))) {
            sum = sum + way;
        }
    }
    if (sum.length() < 1.0e-6) {
        return false;
    }
    delta.out = sum.normalized();
    delta.along = delta.middle.cross(delta.out);
    return true;
}

void build_land(World& world, const Delta& delta) {
    const auto apart = 0.8 * world.net.metres();
    const auto steps = static_cast<int>(1.5 * delta.metres / world.net.metres()) + 1;
    for (auto i = -steps; i <= steps; ++i) {
        for (auto j = -steps; j <= steps; ++j) {
            const auto out = i * apart;
            const auto along = j * apart;
            const auto away = std::sqrt(out * out + along * along);
            const auto here = delta.at(out, along);
            const auto edge = delta.metres * (0.8 + 0.75 * world.dice.waves(here * 70.0, 4, 0.55, 280));
            if (away > edge || out < -0.5 * delta.metres) {
                continue;
            }
            auto& height = world.height[world.net.cell_at(here)];
            if (height <= 0.0F && height > -1500.0F) {
                height = 1.0F + 2.5F * static_cast<float>(1.0 - away / (1.5 * delta.metres));
            }
        }
    }
}

void split(World& world, const Delta& delta) {
    constexpr auto kStretches = 12;
    const auto water = world.water[delta.cell];
    const auto arms = water > 60'000.0F ? 5 : 3;
    for (auto arm = 0; arm < arms; ++arm) {
        const auto wanted = (arm - (arms - 1) / 2.0) * (2.0 / arms);
        auto from = delta.middle;
        auto from_metres = std::clamp(world.height[delta.cell], 2.0F, 6.0F);
        for (auto i = 1; i <= kStretches; ++i) {
            const auto away = 1.25 * delta.metres * i / kStretches;
            const auto winding = delta.at(away, wanted * 0.02 * Ball::kRadiusMetres);
            const auto angle = wanted * step(0.0, 0.6, static_cast<double>(i) / kStretches) +
                               0.5 * world.dice.waves(winding * 60.0, 3, 0.5, 290);
            const auto turn = angle / kTurn - std::floor(angle / kTurn);
            const auto to = delta.at(away * cosine(turn), away * sine(turn));
            const auto to_metres = from_metres * 0.85F;
            const auto share = water / static_cast<float>(arms) / 1'000.0F;
            world.arms.push_back({from, to, from_metres, to_metres, share});
            if (!world.is_land(world.net.cell_at(to))) {
                break;
            }
            from = to;
            from_metres = to_metres;
        }
    }
}

}  // namespace

void Mouths::make_deltas(World& world) {
    std::vector<std::uint32_t> mouths;
    for (const auto cell : world.upwards) {
        if (!world.is_land(world.below[cell]) && world.water[cell] > kGreat && world.warmth[cell] > -4.0F) {
            mouths.push_back(cell);
        }
    }
    std::sort(mouths.begin(), mouths.end(), [&](std::uint32_t one, std::uint32_t other) {
        const auto here = world.water[one];
        const auto there = world.water[other];
        return here != there ? here > there : one < other;
    });
    std::vector<Vector> taken;
    for (const auto cell : mouths) {
        const auto& middle = world.net.direction_of(cell);
        const auto size = static_cast<double>(world.water[cell] / kGreat);
        Delta delta{cell, middle, {}, {}, std::min(62'000.0, 13'000.0 * std::sqrt(size))};
        const auto room = 2.0 * delta.metres / Ball::kRadiusMetres;
        if (std::any_of(taken.begin(), taken.end(),
                        [&](const auto& other) { return (other - middle).length() < room; })) {
            continue;
        }
        taken.push_back(middle);
        if (find_sea(world, delta)) {
            build_land(world, delta);
            split(world, delta);
        }
    }
}

void Mouths::make_green(World& world) {
    std::fill(world.green.begin(), world.green.end(), 0.0F);
    for (const auto cell : world.upwards) {
        const auto water = static_cast<double>(world.water[cell]);
        world.green[cell] = static_cast<float>(1.1 * step(2'500.0, 40'000.0, water));
    }
    // Half as much 9 km further out.
    const auto left = static_cast<float>(bell(std::sqrt(world.net.metres() / 9'000.0)));
    auto next = world.green;
    for (auto round = 0; round < static_cast<int>(26'000.0 / world.net.metres()); ++round) {
        for_each(world.net.cells(), [&](std::uint32_t cell) {
            if (world.is_land(cell)) {
                auto most = world.green[cell];
                for (const auto other : world.net.beside(cell)) {
                    most = std::max(most, left * world.green[other]);
                }
                next[cell] = most;
            }
        });
        world.green.swap(next);
    }
}

}  // namespace vw::planet_maker
