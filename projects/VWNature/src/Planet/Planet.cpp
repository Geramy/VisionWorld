#include <VWNature/Planet/Planet.hpp>

#include <VWNature/Shape/ExactMath.hpp>
#include <VWShared/Globe/Ball.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace vw::nature {
namespace {

using globe::Ball;
using globe::Vector;

constexpr std::uint64_t kBendLayer = 1'000;
constexpr std::uint64_t kHillLayer = 1'100;
constexpr auto kMostWaves = 14;

constexpr auto kSeaDrawnIn = 8.0;

double evened(double metres) {
    return metres > 0.0 ? metres : -kSeaDrawnIn * std::sqrt(-metres);
}

double real(double even) {
    return even > 0.0 ? even : -(even / kSeaDrawnIn) * (even / kSeaDrawnIn);
}

double plan_cell_metres(const Rings& rings) {
    return Ball::kRadiusMetres * 1.5707963267948966 / static_cast<double>(rings.quarter());
}

/// How many waves, each half as long as the one before, cells of this size can show.
int waves_shown(double longest, double cell_metres) {
    auto count = 1;
    for (auto length = longest / 2.0; length > 2.5 * cell_metres && count < kMostWaves;
         length /= 2.0) {
        ++count;
    }
    return count;
}

}  // namespace

Planet::Planet(std::span<const std::byte> plan_file)
    : mark_(PlanFile::mark(plan_file)), plan_(PlanFile::read(plan_file)), noise_(plan_.seed) {
    const auto& rings = plan_.rings;
    evened_.reserve(rings.cells());
    for (const auto metres : plan_.height) {
        evened_.push_back(static_cast<float>(evened(static_cast<double>(metres))));
    }
    // Where the rings around a pole are small, the ground is level, so that it does not
    // matter from where somebody looks at the pole.
    for (const auto pole : {0U, rings.count() - 2}) {
        const auto first = evened_.begin() + rings.first(pole);
        const auto last = evened_.begin() + rings.first(pole + 2);
        std::fill(first, last, *first);
    }
    roughness_.resize(rings.cells());
    for (std::uint32_t ring = 0; ring < rings.count(); ++ring) {
        const auto below = std::min(ring + 1, rings.count() - 1);
        for (std::uint32_t i = 0; i < rings.length(ring); ++i) {
            const auto here = rings.first(ring) + i;
            const auto east = rings.first(ring) + (i + 1) % rings.length(ring);
            const auto south_column = std::uint64_t{i} * rings.length(below) / rings.length(ring);
            const auto south = rings.first(below) + static_cast<std::uint32_t>(south_column);
            roughness_[here] = std::max(std::abs(plan_.height[here] - plan_.height[east]),
                                        std::abs(plan_.height[here] - plan_.height[south]));
        }
    }
}

double Planet::height(const Vector& direction, double cell_metres) const {
    const auto plan_cell = plan_cell_metres(plan_.rings);
    const auto longest = 3.2 * plan_cell;
    const auto count = waves_shown(longest, cell_metres);
    const auto point = direction * (Ball::kRadiusMetres / longest);

    // Bends coasts and slopes, or they would show the cells of the plan.
    const auto bends = std::min(count, 7);
    const Vector bend{noise_.waves(point, bends, 0.5, kBendLayer),
                      noise_.waves(point, bends, 0.5, kBendLayer + 20),
                      noise_.waves(point, bends, 0.5, kBendLayer + 40)};
    const auto around = plan_.rings.around(direction + bend * (0.8 * plan_cell / Ball::kRadiusMetres));
    const auto ground = real(around.of(evened_));

    const auto hills = noise_.waves(point, count, 0.5, kHillLayer);
    const auto rough = 4.0 + 0.5 * around.of(roughness_) + 0.03 * std::abs(ground);
    // Land stays land and sea stays sea.
    return ground + std::min(rough, 0.8 * std::abs(ground)) * std::clamp(hills, -1.0, 1.0);
}

std::vector<float> Planet::heights(const globe::PieceId& piece) const {
    constexpr auto kPoints = globe::PieceId::kCells + 1;
    std::vector<float> found;
    found.reserve(std::size_t{kPoints} * kPoints);
    const auto cell_metres = piece.cell_metres();
    for (std::uint32_t row = 0; row < kPoints; ++row) {
        for (std::uint32_t column = 0; column < kPoints; ++column) {
            const auto direction = piece.direction_at(column, row);
            found.push_back(static_cast<float>(height(direction, cell_metres)));
        }
    }
    return found;
}

double Planet::warmth(const Vector& direction) const {
    return plan_.rings.around(direction).of(plan_.warmth);
}

double Planet::rain(const Vector& direction) const {
    return plan_.rings.around(direction).of(plan_.rain);
}

}  // namespace vw::nature
