#include "Steepness.hpp"

#include <VWNature/Planet/LocalMap.hpp>
#include <VWNature/Shape/ExactMath.hpp>
#include <VWShared/Globe/Ball.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace vw::nature {
namespace {

/// Every so many points it is worked out, and between them blended.
constexpr std::size_t kStride = 16;
/// The land around in which the slope of the plan counts, in metres.
constexpr auto kAround = 900.0;
constexpr auto kPlain = 0.1;
constexpr auto kRock = 0.55;

double measure(const PlanSurface& surface, const globe::Vector& direction) {
    constexpr auto kLongest = 3'000.0;
    const LocalMap map{direction};
    const auto height = [&](double x, double z) {
        return std::max(0.0, surface.height(map.direction_at(x, z), kAround));
    };
    const auto slope = exact::length(height(kAround, 0.0) - height(-kAround, 0.0),
                                     height(0.0, kAround) - height(0.0, -kAround)) / (2.0 * kAround);
    const auto uneven = surface.noise().waves(direction * (globe::Ball::kRadiusMetres / kLongest), 3, 0.6, 1'300);
    return std::clamp((kPlain + 2.2 * slope) * (1.0 + 0.5 * uneven), 0.7 * kPlain, kRock);
}

}  // namespace

Grid<float> Steepness::lay_out(const PlanSurface& surface, const Grid<globe::Vector>& directions) {
    const auto side = directions.side();
    Grid<float> coarse{(side - 1 + kStride - 1) / kStride + 1};
    for (std::size_t z = 0; z < coarse.side(); ++z) {
        for (std::size_t x = 0; x < coarse.side(); ++x) {
            const auto at = directions.index(std::min(x * kStride, side - 1), std::min(z * kStride, side - 1));
            coarse[coarse.index(x, z)] = static_cast<float>(measure(surface, directions[at]));
        }
    }
    Grid<float> steepest{side};
    for (std::size_t cell = 0; cell < steepest.size(); ++cell) {
        const auto x = std::min(cell % side / kStride, coarse.side() - 2);
        const auto z = std::min(cell / side / kStride, coarse.side() - 2);
        const auto right = static_cast<float>(cell % side - x * kStride) / static_cast<float>(kStride);
        const auto up = static_cast<float>(cell / side - z * kStride) / static_cast<float>(kStride);
        const auto from = coarse.index(x, z);
        const auto above = from + coarse.side();
        steepest[cell] = (1.0F - up) * ((1.0F - right) * coarse[from] + right * coarse[from + 1]) +
                         up * ((1.0F - right) * coarse[above] + right * coarse[above + 1]);
    }
    return steepest;
}

}  // namespace vw::nature
