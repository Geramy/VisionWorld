#include <VWNature/Planet/Channels.hpp>

#include <VWShared/Globe/Ball.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace vw::nature {
namespace {

/// Stretches of channels within a block of so many cells each way share an area.
constexpr std::uint32_t kBlock = 8;
/// Cubic kilometres a year. The plan names every river that has more.
constexpr auto kMostUnnamed = 0.85;
/// Metres from one cell to the next.
constexpr auto kLeastFall = 0.05F;

/// All cells of land, each before the one below it.
std::vector<std::uint32_t> sorted_downwards(const PlanetPlan& plan) {
    std::vector<std::uint8_t> above(plan.rings.cells());
    for (std::uint32_t cell = 0; cell < plan.rings.cells(); ++cell) {
        if (plan.below[cell] != cell) {
            ++above[plan.below[cell]];
        }
    }
    std::vector<std::uint32_t> downwards;
    downwards.reserve(plan.rings.cells() / 2);
    for (std::uint32_t start = 0; start < plan.rings.cells(); ++start) {
        // Follows the water until it has to wait for a tributary.
        auto cell = start;
        while (above[cell] == 0 && plan.below[cell] != cell) {
            above[cell] = 0xFF;
            downwards.push_back(cell);
            cell = plan.below[cell];
            --above[cell];
        }
    }
    return downwards;
}

}  // namespace

Channels::Channels(const PlanetPlan& plan, const LakeLevels& lakes)
    : plan_(plan), cells_(plan.rings.cells(), 1), levels_(plan.rings.cells()), areas_(plan.rings.cells(), kNoArea) {
    const auto downwards = sorted_downwards(plan);
    add_up(downwards, lakes);
    part(downwards);
}

double Channels::half_width(double water) {
    // Square kilometres with a metre of rain.
    const auto size = std::sqrt(water * 1'000.0);
    constexpr auto kSmall = 8.0;
    // Great rivers become deeper and faster rather than wider.
    return size < kSmall ? 1.0 + 2.8 * size : (1.0 + 2.8 * kSmall) * std::sqrt(size / kSmall);
}

void Channels::add_up(const std::vector<std::uint32_t>& downwards, const LakeLevels& lakes) {
    for (const auto cell : downwards) {
        cells_[plan_.below[cell]] += cells_[cell];
    }
    for (auto cell = downwards.rbegin(); cell != downwards.rend(); ++cell) {
        const auto land = static_cast<double>(plan_.height[*cell]);
        const auto lake = lakes.at(*cell);
        const auto own = static_cast<float>(
            lake > 0.0 ? lake : land - std::min(0.5 * land, 1.5 + 0.03 * half_width(water(*cell))));
        const auto next = plan_.below[*cell];
        levels_[*cell] = is_land(next) ? std::max(own, levels_[next] + (lake > 0.0 ? 0.0F : kLeastFall)) : std::max(own, kLeastFall);
    }
}

void Channels::part(const std::vector<std::uint32_t>& downwards) {
    const auto& rings = plan_.rings;
    std::uint32_t ring = 0;
    const auto block_of = [&](std::uint32_t cell) {
        ring = rings.ring_of(cell);
        const auto middle = std::min(ring / kBlock * kBlock + kBlock / 2, rings.count() - 1);
        const auto blocks = std::max(1U, rings.length(middle) / kBlock);
        const auto column = std::uint64_t{cell - rings.first(ring)} * blocks / rings.length(ring);
        return rings.first(middle) + static_cast<std::uint32_t>(column);
    };
    for (auto cell = downwards.rbegin(); cell != downwards.rend(); ++cell) {
        const auto next = plan_.below[*cell];
        areas_[*cell] = is_channel(*cell) || !is_land(next) ? block_of(*cell) : areas_[next];
    }
    // The shore, so that beaches do not end in the middle of a cell.
    std::vector<std::uint32_t> shore;
    for (const auto cell : downwards) {
        rings.for_each_beside(cell, 2, [&](std::uint32_t other) {
            if (!is_land(other) && areas_[other] == kNoArea) {
                areas_[other] = kNoArea - 1;
                shore.push_back(other);
            }
        });
    }
    for (const auto cell : shore) {
        auto area = kNoArea;
        rings.for_each_beside(cell, 2, [&](std::uint32_t other) {
            if (is_land(other)) {
                area = std::min(area, areas_[other]);
            }
        });
        areas_[cell] = area;
    }
}

std::optional<std::uint32_t> Channels::above(std::uint32_t cell) const {
    std::optional<std::uint32_t> largest;
    plan_.rings.for_each_beside(cell, 3, [&](std::uint32_t other) {
        if (plan_.below[other] == cell && is_channel(other) && (!largest || cells_[other] > cells_[*largest])) {
            largest = other;
        }
    });
    return largest;
}

double Channels::water(std::uint32_t cell) const {
    if (plan_.river[cell] > 0.0F) {
        return static_cast<double>(plan_.river[cell]);
    }
    constexpr auto kPlanetSquareKm = 4.0 * 3.141592653589793 * globe::Ball::kRadiusMetres * globe::Ball::kRadiusMetres / 1.0e6;
    const auto square_km = kPlanetSquareKm / static_cast<double>(plan_.rings.cells());
    const auto metres = static_cast<double>(plan_.rain[cell]);
    return std::min(kMostUnnamed, static_cast<double>(cells_[cell]) * square_km * metres / 1'000.0);
}

std::uint32_t Channels::area_at(const PlanSurface::Spot& spot) const {
    const auto first = areas_[spot.cells[0]];
    if (std::all_of(spot.cells.begin(), spot.cells.end(), [&](auto cell) { return areas_[cell] == first; })) {
        return first;
    }
    auto nearest = first;
    auto least = 9.0;
    for (const auto cell : spot.cells) {
        const auto apart = spot.planned - plan_.rings.direction_of(cell);
        if (apart.dot(apart) < least) {
            least = apart.dot(apart);
            nearest = areas_[cell];
        }
    }
    return nearest;
}

std::vector<std::uint32_t> Channels::cells_of(std::uint32_t area) const {
    // Every way within an area ends in its block, so all cells hang together from there.
    const auto& rings = plan_.rings;
    const auto ring = rings.ring_of(area);
    const auto blocks = std::max(1U, rings.length(ring) / kBlock);
    const auto block = area - rings.first(ring);
    std::vector<std::uint32_t> found;
    const auto top = ring / kBlock * kBlock;
    for (auto row = top; row < std::min(top + kBlock, rings.count()); ++row) {
        const auto many = std::uint64_t{rings.length(row)};
        for (auto column = block * many / blocks; column < std::min(many, (block + 1) * many / blocks + 1); ++column) {
            const auto cell = rings.first(row) + static_cast<std::uint32_t>(column);
            if (areas_[cell] == area) {
                found.push_back(cell);
            }
        }
    }
    std::vector<std::uint32_t> seen = found;
    std::sort(seen.begin(), seen.end());
    for (std::size_t i = 0; i < found.size(); ++i) {
        rings.for_each_beside(found[i], 3, [&](std::uint32_t other) {
            if (areas_[other] == area) {
                const auto place = std::lower_bound(seen.begin(), seen.end(), other);
                if (place == seen.end() || *place != other) {
                    seen.insert(place, other);
                    found.push_back(other);
                }
            }
        });
    }
    return found;
}

}  // namespace vw::nature
