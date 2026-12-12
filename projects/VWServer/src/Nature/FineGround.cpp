#include <VWServer/Nature/FineGround.hpp>

#include <VWServer/Nature/ExactMath.hpp>

#include <algorithm>
#include <cmath>

namespace vw::server {

using exact::step;

FineGround::Place FineGround::bent(double x, double z, Memory& memory) const {
    const auto bend = [&](std::uint64_t first) {
        return 24.0 * noise_.wave(x / 270.0, z / 270.0, 600 + first, memory.bends[first]) +
               6.0 * noise_.wave(x / 61.0, z / 61.0, 601 + first, memory.bends[first + 1]);
    };
    return {x + bend(0), z + bend(2)};
}

double FineGround::height(double x, double z, const SmoothGround::Point& ground,
                          double desert, Memory& memory) const {
    // Smooth where land and sea meet, as every hump there would be an island.
    const auto calm = step(0.0, 9.0, std::abs(ground.height));
    const auto steep = exact::length(ground.rise_x, ground.rise_z);
    const auto rock = step(0.12, 0.5, steep);

    auto height = ground.height + calm * (1.0 + rock) * (1.0 - 0.7 * desert) * humps(x, z, memory);
    if (rock > 0.0) {
        height += calm * rock * (gullies_.height(x, z, ground.rise_x, ground.rise_z, memory.gullies) + ribs(x, z, memory));
    }
    if (desert > 0.0 && rock < 1.0 && ground.height > 0.0) {
        height += calm * desert * (1.0 - rock) * dunes(x, z, memory);
    }
    return ground.height > 0.0 ? std::max(height, std::min(ground.height, 0.5))
                               : std::min(height, std::max(ground.height, -0.5));
}

double FineGround::humps(double x, double z, Memory& memory) const {
    return 3.6 * noise_.wave(x / 131.0, z / 131.0, 610, memory.humps[0]) +
           1.1 * noise_.wave(x / 37.0, z / 37.0, 611, memory.humps[1]);
}

/// Folding a wave around its middle makes a sharp crest.
double FineGround::ribs(double x, double z, Memory& memory) const {
    auto sum = 0.0;
    auto height = 5.0;
    auto longest = 41.0;
    for (std::size_t i = 0; i < memory.ribs.size(); ++i) {
        const auto crest =
            1.0 - std::abs(noise_.wave(x / longest, z / longest, 620 + i, memory.ribs[i]));
        sum += height * (crest * crest - 0.5);
        height *= 0.44;
        longest *= 0.47;
    }
    return sum;
}

double FineGround::dunes(double x, double z, Memory& memory) const {
    const auto bend = 40.0 * noise_.wave(x / 210.0, z / 210.0, 630, memory.dunes[0]);
    const auto crest =
        1.0 - std::abs(noise_.wave((x + bend) / 150.0, (z - bend) / 70.0, 631, memory.dunes[1]));
    return 9.0 * crest * crest * crest;
}

}  // namespace vw::server
