#include <VWServer/Nature/Lakes.hpp>

#include <VWServer/Land/LandNoise.hpp>
#include <VWServer/Nature/StartHill.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace vw::server {
namespace {

constexpr auto kSquareKilometre = 1'000'000.0F;
/// Less water than this would not fill a lake.
constexpr auto kLeastWater = 1.5F * kSquareKilometre;
constexpr auto kApartMetres = 900.0F;
constexpr std::array kRadii{230.0F, 170.0F, 120.0F, 80.0F};

/// How far the land may lie below the water, and above it.
constexpr auto kMostBelow = 3.0F;
constexpr auto kMostAbove = 7.0F;

/// A number from 0 to 1 from some of the bits.
float share_of(std::uint64_t bits, unsigned from) {
    return static_cast<float>((bits >> from) & 0xFF) / 255.0F;
}

float squared(float value) {
    return value * value;
}

}  // namespace

bool Lakes::Lake::covers(float x, float z) const {
    return std::ranges::any_of(circles, [&](const Circle& circle) {
        return squared(x - circle.x) + squared(z - circle.z) < squared(circle.radius);
    });
}

void Lakes::join(std::vector<Rivers::Reach>& rivers) const {
    std::vector<Circle> taken;
    for (const auto cell : drainage_.upwards()) {
        if (relief_.is_sea[cell] != 0 || drainage_.water(cell) < kLeastWater) {
            continue;
        }
        const auto lake = fit(cell);
        if (!lake) {
            continue;
        }
        const auto& middle = lake->circles.front();
        const auto is_near = [&](const Circle& other) {
            return squared(middle.x - other.x) + squared(middle.z - other.z) < squared(kApartMetres);
        };
        if (std::ranges::any_of(taken, is_near) || !level_rivers(*lake, rivers)) {
            continue;
        }
        taken.push_back(middle);
        for (const auto& circle : lake->circles) {
            rivers.push_back({circle.x, circle.z, circle.x, circle.z, lake->level, lake->level,
                              circle.radius, circle.radius});
        }
    }
}

std::optional<Lakes::Lake> Lakes::fit(std::uint32_t cell) const {
    const auto side = static_cast<std::uint32_t>(relief_.heights.side());
    const auto metres = static_cast<float>(relief_.cell_metres);
    const auto x = static_cast<float>(cell % side) * metres;
    const auto z = static_cast<float>(cell / side) * metres;
    const auto level = relief_.heights[cell] - 1.0F;
    // Nobody who starts here should stand in a lake.
    const auto from_start = std::sqrt(squared(x + static_cast<float>(relief_.corner_x)) +
                                      squared(z + static_cast<float>(relief_.corner_z)));
    if (level < 1.5F || from_start < 2.0F * static_cast<float>(StartHill::kRadius) + 3.0F * kRadii.front()) {
        return std::nullopt;
    }
    const auto bits = LandNoise::mixed(cell);
    for (const auto radius : kRadii) {
        if (!is_flat({x, z, radius}, level)) {
            continue;
        }
        Lake lake{{Circle{x, z, radius}}, level};
        // Bays to a few sides, where the land allows them.
        for (unsigned i = 0; i < 4; ++i) {
            const auto east = share_of(bits, 16 * i) * 2.0F - 1.0F;
            const auto south = share_of(bits, 16 * i + 8) * 2.0F - 1.0F;
            const auto longest = std::max({std::abs(east), std::abs(south), 0.1F});
            const Circle bay{x + east / longest * radius * 0.75F, z + south / longest * radius * 0.75F,
                             radius * (0.35F + 0.3F * std::abs(east * south))};
            if (is_flat(bay, level)) {
                lake.circles.push_back(bay);
            }
        }
        return lake;
    }
    return std::nullopt;
}

bool Lakes::is_flat(const Circle& circle, float level) const {
    const auto metres = static_cast<float>(relief_.cell_metres);
    const auto around = circle.radius + 1.5F * metres;
    const auto last = static_cast<float>(relief_.heights.side() - 1);
    const auto first_x = std::floor((circle.x - around) / metres);
    const auto first_z = std::floor((circle.z - around) / metres);
    const auto steps = std::ceil(2.0F * around / metres) + 1.0F;
    if (first_x < 0.0F || first_z < 0.0F || first_x + steps > last || first_z + steps > last) {
        return false;
    }
    for (auto z = first_z; z <= first_z + steps; z += 1.0F) {
        for (auto x = first_x; x <= first_x + steps; x += 1.0F) {
            if (squared(x * metres - circle.x) + squared(z * metres - circle.z) > squared(around)) {
                continue;
            }
            const auto cell = relief_.heights.index(static_cast<std::size_t>(x), static_cast<std::size_t>(z));
            const auto above = relief_.heights[cell] - level;
            if (relief_.is_sea[cell] != 0 || above < -kMostBelow || above > kMostAbove) {
                return false;
            }
        }
    }
    return true;
}

bool Lakes::level_rivers(const Lake& lake, std::vector<Rivers::Reach>& rivers) {
    auto changed = rivers;
    for (auto& reach : changed) {
        const bool starts = lake.covers(reach.x, reach.z);
        const bool ends = lake.covers(reach.next_x, reach.next_z);
        if (ends && !starts && reach.level < lake.level) {
            return false;
        }
        if (starts) {
            reach.level = lake.level;
        }
        if (ends) {
            reach.next_level = lake.level;
        }
        if (reach.next_level > reach.level) {
            return false;
        }
    }
    rivers = std::move(changed);
    return true;
}

}  // namespace vw::server
