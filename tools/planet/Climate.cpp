#include "Climate.hpp"

#include "Exact.hpp"
#include "ForEach.hpp"

#include <VWShared/Globe/Ball.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace vw::planet_maker {
namespace {

using globe::Vector;

/// The weather needs no small cells.
constexpr std::uint32_t kQuarter = 128;
constexpr auto kRounds = 160;

/// Eastwards at this place. Not for the poles themselves.
Vector east_of(const Vector& direction) {
    return Vector{direction.z, 1.0e-12, -direction.x}.normalized();
}

/// The sine of the latitude, winding, so that no climate ends at a straight line.
double latitude(const Dice& dice, const Vector& direction) {
    return std::abs(direction.y + 0.13 * dice.waves(direction * 2.4, 4, 0.55, 340));
}

class Winds {
public:
    explicit Winds(const World& world)
        : world_(world), net_(kQuarter), is_sea_(net_.cells()), from_(net_.cells()), climb_(net_.cells()) {
        find_land();
        find_ways();
    }

    /// Rain for each coarse cell, in no unit.
    [[nodiscard]] std::vector<float> rain() const {
        std::vector<float> carried(net_.cells(), 0.5F);
        auto next = carried;
        std::vector<float> rain(net_.cells());
        for (auto round = 0; round < kRounds; ++round) {
            for_each(net_.cells(), [&](std::uint32_t cell) { move(cell, carried, next, rain); });
            carried.swap(next);
        }
        for (auto round = 0; round < 3; ++round) {
            auto smooth = rain;
            for_each(net_.cells(), [&](std::uint32_t cell) {
                auto sum = 5.0F * rain[cell];
                for (const auto other : net_.beside(cell)) {
                    sum += rain[other];
                }
                smooth[cell] = sum / (5.0F + static_cast<float>(net_.beside(cell).size()));
            });
            rain.swap(smooth);
        }
        return rain;
    }

    [[nodiscard]] const RingNet& net() const { return net_; }

private:
    void find_land() {
        std::vector<float> count(net_.cells());
        std::vector<float> sea(net_.cells());
        height_.resize(net_.cells());
        for (std::uint32_t cell = 0; cell < world_.net.cells(); ++cell) {
            const auto coarse = net_.cell_at(world_.net.direction_of(cell));
            count[coarse] += 1.0F;
            height_[coarse] += std::max(0.0F, world_.height[cell]);
            sea[coarse] += world_.is_land(cell) ? 0.0F : 1.0F;
        }
        for (std::uint32_t cell = 0; cell < net_.cells(); ++cell) {
            height_[cell] /= std::max(1.0F, count[cell]);
            is_sea_[cell] = sea[cell] * 2.0F > count[cell] ? 1 : 0;
        }
    }

    /// Trade winds to the west near the equator, west winds further out, as on Earth.
    void find_ways() {
        const auto reach = 1.5 * 6.28 / (4.0 * kQuarter);
        for_each(net_.cells(), [&](std::uint32_t cell) {
            const auto& here = net_.direction_of(cell);
            const auto away = latitude(world_.dice, here);
            const auto east = east_of(here);
            const auto north = here.cross(east);
            const auto hemisphere = here.y > 0.0 ? 1.0 : -1.0;
            const auto eastwards = away < 0.5    ? step(0.38, 0.5, away) - 1.0
                                   : away < 0.87 ? step(0.5, 0.62, away)
                                                 : -0.6;
            const auto northwards = (away < 0.5 ? -0.45 : 0.3) * hemisphere;
            const auto gusts = world_.dice.bend(here * 2.2, 3, 0.5, 300);
            const auto wind = east * (eastwards + 0.5 * gusts.x) + north * (northwards + 0.5 * gusts.y);
            const auto step_back = wind * (reach / std::max(0.3, wind.length()));
            from_[cell] = net_.cell_at(here - step_back);
            climb_[cell] = height_[cell] - height_[from_[cell]];
        });
    }

    void move(std::uint32_t cell, const std::vector<float>& carried, std::vector<float>& next,
              std::vector<float>& rain) const {
        const auto away = latitude(world_.dice, net_.direction_of(cell));
        auto beside = 0.0F;
        for (const auto other : net_.beside(cell)) {
            beside += carried[other];
        }
        beside /= static_cast<float>(net_.beside(cell).size());
        const auto arrives = 0.75F * carried[from_[cell]] + 0.25F * beside;
        if (is_sea_[cell] != 0) {
            const auto full = std::clamp(1.15 - 1.1 * away * away, 0.1, 1.1);
            next[cell] = static_cast<float>(mix(static_cast<double>(arrives), full, 0.22));
            rain[cell] = arrives * 0.05F;
            return;
        }
        // Wet around the equator and in the west winds, dry in between.
        const auto band = 0.42 + 0.95 * bell(away / 0.22) + 0.25 * bell((away - 0.78) / 0.17) -
                          0.27 * bell((away - 0.44) / 0.12);
        const auto climb = static_cast<double>(std::max(0.0F, climb_[cell]));
        const auto share = std::clamp(0.055 * band + 0.00022 * climb, 0.008, 0.3);
        rain[cell] = arrives * static_cast<float>(share);
        // Plants give some of it back.
        next[cell] = arrives - (climb > 150.0 ? 0.75F : 0.36F) * rain[cell];
    }

    const World& world_;
    RingNet net_;
    std::vector<float> height_;
    std::vector<std::uint8_t> is_sea_;
    std::vector<std::uint32_t> from_;
    std::vector<float> climb_;
};

}  // namespace

void Climate::settle(World& world) {
    const Winds winds{world};
    const auto coarse = winds.rain();
    const auto& rings = winds.net().rings();
    const auto reach = 1.6 * winds.net().metres() / globe::Ball::kRadiusMetres;
    for_each(world.net.cells(), [&](std::uint32_t cell) {
        const auto& here = world.net.direction_of(cell);
        const auto bent = (here + world.dice.bend(here * 8.0, 5, 0.55, 350) * (2.2 * reach)).normalized();
        const auto east = east_of(bent);
        const auto north = bent.cross(east);
        auto amount = 2.0 * rings.around(bent).of(coarse);
        for (const auto way : {reach, -reach}) {
            amount += rings.around(bent + east * way).of(coarse) + rings.around(bent + north * way).of(coarse);
        }
        amount *= 43.0 / 6.0 * (1.0 + 0.75 * world.dice.waves(here * 11.0, 6, 0.55, 320));
        world.rain[cell] = static_cast<float>(std::clamp(amount + 0.07, 0.02, 4.0));

        const auto away = here.y * here.y;
        const auto above = static_cast<double>(std::max(0.0F, world.height[cell]));
        world.warmth[cell] = static_cast<float>(29.0 - 56.0 * away * (0.75 + 0.25 * away) +
                                                5.0 * world.dice.waves(here * 3.0, 5, 0.5, 330) - 0.0062 * above);
    });
}

}  // namespace vw::planet_maker
