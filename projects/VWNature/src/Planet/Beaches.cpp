#include "Beaches.hpp"

#include <VWNature/Shape/ExactMath.hpp>
#include <VWNature/Shape/Relief.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace vw::nature {
namespace {

constexpr auto kWidest = 130.0;
/// Metres up for each metre from the water, and down into it.
constexpr auto kSlope = 0.028;
constexpr auto kSlopeBelow = 0.035;
/// So far around a place it counts how much is land.
constexpr auto kLookAround = 450.0;
constexpr auto kFar = 1.0e6F;

/// The mean over a square of cells around each cell.
Grid<float> spread(const Grid<float>& values, std::size_t reach) {
    const auto side = values.side();
    auto rows = values;
    auto result = values;
    const auto run = [&](const Grid<float>& from, Grid<float>& to, std::size_t step, std::size_t line) {
        for (std::size_t i = 0; i < side; ++i) {
            const auto at = [&](std::size_t j) -> const float& { return from[i * line + j * step]; };
            auto sum = 0.0;
            for (std::size_t j = 0; j < std::min(reach, side); ++j) {
                sum += double{at(j)};
            }
            for (std::size_t j = 0; j < side; ++j) {
                sum += j + reach < side ? double{at(j + reach)} : 0.0;
                sum -= j > reach ? double{at(j - reach - 1)} : 0.0;
                to[i * line + j * step] = static_cast<float>(sum / static_cast<double>(2 * reach + 1));
            }
        }
    };
    run(values, rows, 1, side);
    run(rows, result, side, 1);
    return result;
}

/// How far each cell is from the nearest with 0, in cells (after Borgefors).
void measure(Grid<float>& away) {
    const auto side = away.side();
    constexpr auto kDiagonal = 1.36F;
    const auto look = [&](std::size_t cell, std::size_t other, float metres) {
        away[cell] = std::min(away[cell], away[other] + metres);
    };
    for (std::size_t z = 1; z + 1 < side; ++z) {
        for (std::size_t x = 1; x + 1 < side; ++x) {
            const auto cell = away.index(x, z);
            look(cell, cell - 1, 0.96F);
            look(cell, cell - side, 0.96F);
            look(cell, cell - side - 1, kDiagonal);
            look(cell, cell - side + 1, kDiagonal);
        }
    }
    for (auto z = side - 2; z > 0; --z) {
        for (auto x = side - 2; x > 0; --x) {
            const auto cell = away.index(x, z);
            look(cell, cell + 1, 0.96F);
            look(cell, cell + side, 0.96F);
            look(cell, cell + side + 1, kDiagonal);
            look(cell, cell + side - 1, kDiagonal);
        }
    }
}

}  // namespace

void Beaches::lay(Grid<float>& ground, double cell_metres) {
    const auto side = ground.side();
    Grid<float> land{side};
    Grid<float> to_sea{side, kFar};
    Grid<float> to_land{side, kFar};
    Grid<float> high{side};
    auto has_sea = false;
    for (std::size_t cell = 0; cell < ground.size(); ++cell) {
        if (ground[cell] >= Relief::kWall) {
            land[cell] = 0.5F;
            continue;
        }
        const auto is_land = ground[cell] > 0.0F;
        land[cell] = is_land ? 1.0F : 0.0F;
        high[cell] = is_land ? std::min(ground[cell], 120.0F) : 0.0F;
        (is_land ? to_land : to_sea)[cell] = 0.0F;
        has_sea = has_sea || !is_land;
    }
    if (!has_sea) {
        return;
    }
    measure(to_sea);
    measure(to_land);
    const auto reach = static_cast<std::size_t>(kLookAround / cell_metres);
    const auto share = spread(land, reach);
    const auto near_high = spread(high, reach / 2);

    for (std::size_t cell = 0; cell < ground.size(); ++cell) {
        const auto is_land = ground[cell] > 0.0F;
        const auto cells = double{is_land ? to_sea[cell] : to_land[cell]};
        const auto away = std::max(0.0, cells - 0.5) * cell_metres;
        if (ground[cell] >= Relief::kWall || away > 2.5 * kWidest) {
            continue;
        }
        // A straight coast has land on half of its surroundings.
        const auto bay = exact::step(0.36, 0.66, double{share[cell]});
        const auto gentle = 1.0 - exact::step(6.0, 26.0, double{near_high[cell]});
        const auto width = kWidest * bay * gentle;
        if (width < 12.0) {
            continue;
        }
        if (is_land) {
            const auto sand = 0.15 + kSlope * away;
            const auto keeps = 1.0 - exact::step(width, 1.8 * width + 30.0, away);
            ground[cell] = static_cast<float>(exact::mix(double{ground[cell]}, std::min(double{ground[cell]}, sand), keeps));
        } else {
            const auto sand = -0.15 - kSlopeBelow * away;
            const auto keeps = 1.0 - exact::step(width, 2.2 * width, away);
            ground[cell] = static_cast<float>(exact::mix(double{ground[cell]}, sand, keeps));
        }
    }
}

}  // namespace vw::nature
