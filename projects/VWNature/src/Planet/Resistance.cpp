#include "Resistance.hpp"

#include <VWNature/Shape/ExactMath.hpp>
#include <VWShared/Globe/Ball.hpp>

#include <algorithm>
#include <cmath>

namespace vw::nature {

Grid<float> Resistance::lay_out(const SpaceNoise& noise, const Grid<globe::Vector>& directions, std::size_t stride) {
    constexpr auto kLongest = 4'000.0;
    constexpr auto kShortest = 190.0;
    Grid<float> resistance{(directions.side() - 1) / stride + 1};
    const auto side = resistance.side();
    for (std::size_t cell = 0; cell < resistance.size(); ++cell) {
        const auto& direction = directions[directions.index(cell % side * stride, cell / side * stride)];
        const auto waves = noise.waves(direction * (globe::Ball::kRadiusMetres / kLongest), 5, 0.75, 1'250);
        // In even land the shortest ways would follow the lines of the grid.
        const auto stones = noise.wave(direction * (globe::Ball::kRadiusMetres / kShortest), 1'260);
        resistance[cell] = static_cast<float>((0.4 + 1.4 * exact::step(-0.1, 1.0, std::abs(waves))) *
                                              std::max(0.25, 1.0 + 1.5 * stones));
    }
    return resistance;
}

}  // namespace vw::nature
