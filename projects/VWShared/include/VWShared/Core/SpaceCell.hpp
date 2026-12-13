#pragma once

#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <bit>
#include <compare>
#include <cstdint>
#include <cstdlib>

namespace vw {

/// One of the cubes that fill all space, counted from the middle of the planet. Whoever sorts
/// things into them finds what is near without looking at the rest, and no place on the
/// planet is special.
template <std::int64_t kMetres>
    requires(std::has_single_bit(static_cast<std::uint64_t>(kMetres)))
struct SpaceCell {
    static constexpr std::int64_t kSizeMetres = kMetres;

    [[nodiscard]] static constexpr SpaceCell containing(const globe::Place& place) {
        // Rounds down, also below zero.
        constexpr auto kShift = std::countr_zero(static_cast<std::uint64_t>(
            kMetres * static_cast<std::int64_t>(globe::Place::kStepsPerMetre)));
        return {place.z >> kShift, place.y >> kShift, place.x >> kShift};
    }
    [[nodiscard]] static SpaceCell containing(const wire::WorldPosition& position) {
        return containing(place_of(position));
    }

    /// 0 for the cell itself, 1 for the 26 around it, and so on.
    [[nodiscard]] std::int64_t rings_to(const SpaceCell& other) const {
        return std::max({std::abs(z - other.z), std::abs(y - other.y), std::abs(x - other.x)});
    }

    /// Different for any two that are less than 2 million cells from each other.
    [[nodiscard]] constexpr std::uint64_t packed() const {
        const auto bits = [](std::int64_t value) {
            return static_cast<std::uint64_t>(value) & 0x1F'FFFFU;
        };
        return bits(x) | bits(y) << 21U | bits(z) << 42U;
    }

    /// Cells in a row along x follow each other.
    [[nodiscard]] auto operator<=>(const SpaceCell&) const = default;

    std::int64_t z = 0;
    std::int64_t y = 0;
    std::int64_t x = 0;
};

/// Calls `visit` with each entry of `sorted` whose cell is at most so many rings from `centre`.
/// `lower_bound(cell)` finds the first entry that is not before a cell, and `cell_of(entry)`
/// its cell. It looks only where there is something, not at every cell.
template <typename Cell, typename End, typename LowerBound, typename CellOf, typename Visit>
void for_each_around(const Cell& centre, std::int64_t rings, End end, LowerBound&& lower_bound,
                     CellOf&& cell_of, Visit&& visit) {
    const Cell low{centre.z - rings, centre.y - rings, centre.x - rings};
    const Cell high{centre.z + rings, centre.y + rings, centre.x + rings};
    for (auto entry = lower_bound(low); entry != end;) {
        const Cell cell = cell_of(entry);
        if (cell > high) {
            return;
        }
        if (cell.y < low.y) {
            entry = lower_bound(Cell{cell.z, low.y, low.x});
        } else if (cell.y > high.y) {
            entry = lower_bound(Cell{cell.z + 1, low.y, low.x});
        } else if (cell.x < low.x) {
            entry = lower_bound(Cell{cell.z, cell.y, low.x});
        } else if (cell.x > high.x) {
            entry = lower_bound(Cell{cell.z, cell.y + 1, low.x});
        } else {
            visit(*entry);
            ++entry;
        }
    }
}

}  // namespace vw
