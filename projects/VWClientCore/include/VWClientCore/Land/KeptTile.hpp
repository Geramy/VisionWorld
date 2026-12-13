#pragma once

#include <VWShared/Globe/PieceId.hpp>

#include <algorithm>
#include <compare>
#include <cstddef>
#include <cstdint>

namespace vw::client {

/// A square of ground whose look is kept in a picture; see KeptGround. It counts in cells of the
/// finest land, which are about a metre, and never reaches over the edge of a piece.
struct KeptTile {
    static constexpr std::size_t kRings = 9;
    /// Points along a side, 1/128 of a cell apart in the innermost ring and twice as far in each next one.
    static constexpr std::int64_t kPoints = 64;
    static constexpr std::int64_t kPerSide = 16;

    [[nodiscard]] static constexpr double cells_of(std::size_t ring) {
        return 0.5 * static_cast<double>(std::int64_t{1} << ring);
    }
    [[nodiscard]] static constexpr double cells_per_point(std::size_t ring) {
        return cells_of(ring) / static_cast<double>(kPoints);
    }

    /// The piece of this patch of the ball where it lies. No land has that number where the patch
    /// is at its end.
    [[nodiscard]] constexpr globe::PieceId piece(std::uint8_t patch) const {
        return {.patch = patch,
                .level = globe::PieceId::kFinest,
                .column = static_cast<std::uint32_t>(x >> piece_shift()),
                .row = static_cast<std::uint32_t>(z >> piece_shift())};
    }

    /// From the corner of the piece.
    [[nodiscard]] constexpr double x_in_piece() const { return in_piece(x); }
    [[nodiscard]] constexpr double z_in_piece() const { return in_piece(z); }

    /// Where it lies in the picture of its ring, counted in tiles.
    [[nodiscard]] constexpr std::size_t column() const { return static_cast<std::size_t>(x & (kPerSide - 1)); }
    [[nodiscard]] constexpr std::size_t row() const { return static_cast<std::size_t>(z & (kPerSide - 1)); }
    [[nodiscard]] constexpr std::size_t slot() const {
        return row() * static_cast<std::size_t>(kPerSide) + column();
    }

    /// The larger of how far it is along x and along z.
    [[nodiscard]] constexpr double distance_from(double place_x, double place_z) const {
        const auto size = cells_of(ring);
        const auto along = [&](double place, std::int64_t number) {
            const auto low = static_cast<double>(number) * size;
            return std::max({low - place, place - (low + size), 0.0});
        };
        return std::max(along(place_x, x), along(place_z, z));
    }

    [[nodiscard]] auto operator<=>(const KeptTile&) const = default;

    std::size_t ring = 0;
    /// Counted in tiles of this ring from the corner of the patch, along its columns and rows.
    std::int64_t x = 0;
    std::int64_t z = 0;

private:
    /// A tile of the outermost ring is as large as a piece.
    static_assert(0.5 * static_cast<double>(std::int64_t{1} << (kRings - 1)) ==
                  double{globe::PieceId::kCells});
    [[nodiscard]] constexpr std::size_t piece_shift() const { return kRings - 1 - ring; }
    [[nodiscard]] constexpr double in_piece(std::int64_t number) const {
        return static_cast<double>(number & ((std::int64_t{1} << piece_shift()) - 1)) * cells_of(ring);
    }
};

}  // namespace vw::client
