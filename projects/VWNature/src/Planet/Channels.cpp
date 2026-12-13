#include <VWNature/Planet/Channels.hpp>

#include <VWShared/Globe/Ball.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>

namespace vw::nature {
namespace {

/// Stretches of channels within a block of so many cells each way share an area.
constexpr std::uint32_t kBlock = 8;
/// Cubic kilometres a year. The plan names every river that has more.
constexpr auto kMostUnnamed = 0.85;
/// Metres from one cell to the next.
constexpr auto kLeastFall = 0.05F;

/// How many cells the water of each comes from, with itself.
std::vector<std::uint32_t> added_up(const KeptPlan& plan, const std::vector<std::uint32_t>& downwards) {
    std::vector<std::uint32_t> cells(plan.rings.cells(), 1);
    for (const auto cell : downwards) {
        cells[plan.below[cell]] += cells[cell];
    }
    return cells;
}

template <typename Value>
FewCells<Value> kept(const std::vector<Value>& values, Value usual) {
    return {static_cast<std::uint32_t>(values.size()), usual, [&](std::uint32_t cell) { return values[cell]; }};
}

/// All cells of land, each before the one below it.
std::vector<std::uint32_t> sorted_downwards(const KeptPlan& plan) {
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

Channels::Channels(const KeptPlan& plan, const LakeLevels& lakes) : Channels(plan, lakes, sorted_downwards(plan)) {}

Channels::Channels(const KeptPlan& plan, const LakeLevels& lakes, const Cells& downwards)
    : plan_(plan),
      cells_(kept(added_up(plan, downwards), 1U)),
      levels_(kept(levels_of(downwards, lakes), 0.0F)),
      areas_(plan.rings.cells()) {
    const auto areas = areas_of(downwards);
    area_names_ = areas;
    std::ranges::sort(area_names_);
    const auto again = std::ranges::unique(area_names_);
    area_names_.erase(again.begin(), again.end());
    area_names_.shrink_to_fit();
    if (area_names_.size() > std::size_t{std::numeric_limits<std::uint16_t>::max()} + 1) {
        throw std::runtime_error("The planet has too many rivers.");
    }
    for (std::size_t cell = 0; cell < areas.size(); ++cell) {
        // Most cells have the area of the one before.
        areas_[cell] = cell > 0 && areas[cell] == areas[cell - 1]
                           ? areas_[cell - 1]
                           : static_cast<std::uint16_t>(std::ranges::lower_bound(area_names_, areas[cell]) -
                                                        area_names_.begin());
    }
}

double Channels::half_width(double water) {
    // Square kilometres with a metre of rain.
    const auto size = std::sqrt(water * 1'000.0);
    constexpr auto kSmall = 8.0;
    // Great rivers become deeper and faster rather than wider.
    return size < kSmall ? 1.0 + 2.8 * size : (1.0 + 2.8 * kSmall) * std::sqrt(size / kSmall);
}

std::vector<float> Channels::levels_of(const Cells& downwards, const LakeLevels& lakes) const {
    std::vector<float> levels(plan_.rings.cells());
    for (auto cell = downwards.rbegin(); cell != downwards.rend(); ++cell) {
        const auto land = static_cast<double>(plan_.height[*cell]);
        const auto lake = lakes.at(*cell);
        const auto own = static_cast<float>(
            lake > 0.0 ? lake : land - std::min(0.5 * land, 1.5 + 0.03 * half_width(water(*cell))));
        const auto next = plan_.below[*cell];
        levels[*cell] = is_land(next) ? std::max(own, levels[next] + (lake > 0.0 ? 0.0F : kLeastFall)) : std::max(own, kLeastFall);
    }
    return levels;
}

Channels::Cells Channels::areas_of(const Cells& downwards) const {
    Cells areas(plan_.rings.cells(), kNoArea);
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
        areas[*cell] = is_channel(*cell) || !is_land(next) ? block_of(*cell) : areas[next];
    }
    // The shore, so that beaches do not end in the middle of a cell.
    std::vector<std::uint32_t> shore;
    for (const auto cell : downwards) {
        rings.for_each_beside(cell, 2, [&](std::uint32_t other) {
            if (!is_land(other) && areas[other] == kNoArea) {
                areas[other] = kNoArea - 1;
                shore.push_back(other);
            }
        });
    }
    for (const auto cell : shore) {
        auto area = kNoArea;
        rings.for_each_beside(cell, 2, [&](std::uint32_t other) {
            if (is_land(other)) {
                area = std::min(area, areas[other]);
            }
        });
        areas[cell] = area;
    }
    return areas;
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
    const auto first = area(spot.cells[0]);
    if (std::all_of(spot.cells.begin(), spot.cells.end(), [&](auto cell) { return area(cell) == first; })) {
        return first;
    }
    auto nearest = first;
    auto least = 9.0;
    for (const auto cell : spot.cells) {
        const auto apart = spot.planned - plan_.rings.direction_of(cell);
        if (apart.dot(apart) < least) {
            least = apart.dot(apart);
            nearest = area(cell);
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
    const auto name = std::ranges::lower_bound(area_names_, area) - area_names_.begin();
    std::vector<std::uint32_t> found;
    const auto top = ring / kBlock * kBlock;
    for (auto row = top; row < std::min(top + kBlock, rings.count()); ++row) {
        const auto many = std::uint64_t{rings.length(row)};
        for (auto column = block * many / blocks; column < std::min(many, (block + 1) * many / blocks + 1); ++column) {
            const auto cell = rings.first(row) + static_cast<std::uint32_t>(column);
            if (areas_[cell] == name) {
                found.push_back(cell);
            }
        }
    }
    std::vector<std::uint32_t> seen = found;
    std::sort(seen.begin(), seen.end());
    for (std::size_t i = 0; i < found.size(); ++i) {
        rings.for_each_beside(found[i], 3, [&](std::uint32_t other) {
            if (areas_[other] == name) {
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
