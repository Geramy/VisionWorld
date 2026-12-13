#include <VWNature/Planet/PlanSurface.hpp>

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

/// The longest hills and bends, in cells of the plan.
constexpr auto kLongest = 3.2;
/// How far places are moved, in cells of the plan.
constexpr auto kBend = 0.8;
constexpr auto kMostBends = 7;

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

PlanSurface::PlanSurface(const PlanetPlan& plan)
    : plan_(plan),
      noise_(plan.seed),
      plan_cell_metres_(Ball::kRadiusMetres * 1.5707963267948966 / static_cast<double>(plan.rings.quarter())),
      lakes_(plan) {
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

Vector PlanSurface::bent(const Vector& direction, double cell_metres) const {
    const auto longest = kLongest * plan_cell_metres_;
    const auto point = direction * (Ball::kRadiusMetres / longest);
    const auto count = std::min(waves_shown(longest, cell_metres), kMostBends);
    const Vector bend{noise_.waves(point, count, 0.5, kBendLayer),
                      noise_.waves(point, count, 0.5, kBendLayer + 20),
                      noise_.waves(point, count, 0.5, kBendLayer + 40)};
    return direction + bend * (kBend * plan_cell_metres_ / Ball::kRadiusMetres);
}

Vector PlanSurface::unbent(const Vector& planned) const {
    auto direction = planned;
    for (auto i = 0; i < 12; ++i) {
        // Half of what is missing: steep bends would throw a whole step too far.
        direction = (direction + (planned - bent(direction, 100.0)) * 0.6).normalized();
    }
    return direction;
}

PlanSurface::Spot PlanSurface::spot(const Vector& direction, double cell_metres) const {
    const auto longest = kLongest * plan_cell_metres_;
    const auto planned = bent(direction, cell_metres);
    const auto around = plan_.rings.around(planned);
    const auto ground = real(around.of(evened_));
    const auto hills = noise_.waves(direction * (Ball::kRadiusMetres / longest), waves_shown(longest, cell_metres),
                                    0.5, kHillLayer);
    const auto rough = 4.0 + 0.5 * around.of(roughness_) + 0.03 * std::abs(ground);
    // Land stays land and sea stays sea.
    const auto rolling = ground + std::min(rough, 0.8 * std::abs(ground)) * std::clamp(hills, -1.0, 1.0);

    const auto share = [](const std::array<double, 4>& weights) { return weights[2] / (weights[1] + weights[2]); };
    const auto south = share(around.down);
    const auto east = share(around.along[1]);
    const auto south_east = share(around.along[2]);
    const std::array cells{around.cells[1][1], around.cells[1][2], around.cells[2][1], around.cells[2][2]};
    const auto shore = lakes_.shore(cells,
                                    {(1.0 - south) * (1.0 - east), (1.0 - south) * east, south * (1.0 - south_east),
                                     south * south_east},
                                    rolling);
    return {shore.ground, shore.level, planned, cells};
}

}  // namespace vw::nature
