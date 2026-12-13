#include "Heights.hpp"

#include "Exact.hpp"
#include "ForEach.hpp"

#include <algorithm>
#include <cmath>

namespace vw::planet_maker {

using globe::Vector;

Heights::Heights(World& world, double land) : world_(world), plates_(world.dice), lies_(world.net.cells()) {
    const auto cells = world_.net.cells();
    for_each(cells, [&](std::uint32_t cell) { lies_[cell] = plates_.lie(world_.net.direction_of(cell)); });

    // The sea stands so high that the wanted share of the planet is land.
    std::vector<float> crusts(cells);
    for (std::uint32_t cell = 0; cell < cells; ++cell) {
        crusts[cell] = static_cast<float>(lies_[cell].crust);
    }
    const auto middle = crusts.begin() + static_cast<std::ptrdiff_t>((1.0 - land) * cells);
    std::nth_element(crusts.begin(), middle, crusts.end());
    const double coast = *middle;

    for_each(cells, [&](std::uint32_t cell) {
        const auto& here = world_.net.direction_of(cell);
        const auto inland = lies_[cell].crust - coast;
        world_.height[cell] = static_cast<float>(inland > 0.0 ? land_height(here, lies_[cell], inland)
                                                              : sea_height(here, lies_[cell], inland));
    });
}

double Heights::land_height(const Vector& here, const Plates::Lie& lie, double inland) const {
    const auto& dice = world_.dice;
    const auto peaks = std::max(0.25, 1.0 + 0.9 * dice.waves(here * 30.0, 5, 0.55, 200));
    const auto hills = step(-0.1, 0.55, dice.waves(here * 5.0, 5, 0.55, 210));
    const auto from_coast = step(0.0, 0.25, inland);
    auto metres = 20.0 + 260.0 * step(0.0, 1.2, inland) + 420.0 * hills * from_coast;
    metres += (2500.0 * lie.belt * lie.belt * peaks + 700.0 * lie.high) *
              mix(0.35, 1.0, step(0.0, 0.12, inland));
    metres -= 250.0 * lie.rift * from_coast;
    metres *= 1.0 + 0.35 * dice.waves(here * 60.0, 4, 0.55, 220);
    // Some plains lie so low that lakes and inland seas fill them.
    const auto low = step(0.42, 0.7, dice.waves(here * 7.0, 4, 0.5, 230));
    return metres - 420.0 * low * step(0.15, 0.4, inland) * (1.0 - std::min(1.0, lie.high));
}

double Heights::sea_height(const Vector& here, const Plates::Lie& lie, double inland) const {
    const auto& dice = world_.dice;
    const auto out = -inland;
    auto metres = out < 0.22  ? -140.0 * out / 0.22
                  : out < 0.5 ? mix(-140.0, -2600.0, step(0.0, 1.0, (out - 0.22) / 0.28))
                              : mix(-2600.0, -4200.0, step(0.5, 1.5, out));
    metres += 300.0 * dice.waves(here * 12.0, 6, 0.55, 240) * step(0.2, 0.6, out);
    metres += 1500.0 * lie.rift * step(0.3, 0.8, out);
    metres -= 1600.0 * std::max(0.0, lie.belt - 0.5) * step(0.25, 0.6, out);
    if (out > 0.22) {
        metres = std::max(metres, hot_spot_height(here));
    }

    // Chains of islands where one plate dives below another, and along some lines of hot rock.
    const auto cones = dice.waves(here * 38.0, 3, 0.6, 250);
    const auto hot = step(0.33, 0.52, dice.waves(here * 3.3, 3, 0.5, 260));
    const auto line = step(-0.04, 0.06, 0.05 - std::abs(dice.waves(here * 4.2, 2, 0.5, 265)));
    const auto chain = std::max(1.15 * lie.arc * step(0.12, 0.6, out), hot * line);
    if (chain > 0.05) {
        metres = std::max(metres, mix(metres, 2900.0 * cones - 380.0, std::min(1.0, 1.6 * chain)));
    }
    return out < 0.12 ? std::min(metres, 300.0) : metres;
}

double Heights::hot_spot_height(const Vector& here) const {
    auto metres = -1.0e9;
    for (const auto& spot : plates_.hot_spots()) {
        const auto away = (here - spot.middle).length();
        if (away < 2.2 * spot.radius) {
            const auto ragged = 1.0 + 1.5 * world_.dice.waves(here * 34.0, 5, 0.6, 255);
            const auto cone = 1.0 - away / spot.radius * ragged;
            metres = std::max(metres, cone > 0.0 ? spot.metres * cone + 5.0 : 2600.0 * cone);
        }
    }
    return metres;
}

std::vector<float> Heights::rise() const {
    auto rise = world_.height;
    for (auto& metres : rise) {
        metres = std::max(0.0F, metres);
    }
    return rise;
}

void Heights::settle() {
    std::vector<float> heights;
    heights.reserve(world_.upwards.size());
    for (const auto cell : world_.upwards) {
        heights.push_back(world_.height[cell]);
    }
    const auto top = heights.begin() + static_cast<std::ptrdiff_t>(static_cast<double>(heights.size()) * 0.999);
    std::nth_element(heights.begin(), top, heights.end());
    const auto scale = 3600.0F / *top;
    for (const auto cell : world_.upwards) {
        auto& height = world_.height[cell];
        const auto share = std::min(1.45F, height * scale / 3600.0F);
        // Lifts plains and hills less than mountains.
        height = share > 1.0F ? 3600.0F + 2500.0F * (share - 1.0F)
                              : 3600.0F * std::sqrt(share) * (0.35F + 0.65F * share);
    }
}

void Heights::make_hollows() {
    for_each(world_.net.cells(), [&](std::uint32_t cell) {
        if (!world_.is_land(cell)) {
            return;
        }
        const auto waves = world_.dice.waves(world_.net.direction_of(cell) * 24.0, 4, 0.5, 270);
        const auto wet = step(0.1, 0.7, static_cast<double>(world_.rain[cell]));
        const auto deep = 90.0 * step(0.36, 0.6, waves) * wet + 60.0 * lies_[cell].rift;
        world_.height[cell] = static_cast<float>(std::max(1.0, world_.height[cell] - deep));
    });
}

}  // namespace vw::planet_maker
