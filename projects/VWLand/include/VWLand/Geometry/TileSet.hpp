#pragma once

#include <VWLand/Geometry/Tile.hpp>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>

namespace vw::land {

/// Some of the tiles of one city, in any shape.
class TileSet {
public:
    using Row = std::uint64_t;
    static_assert(Tile::kPerSide == 64, "a row is one 64-bit number");

    TileSet() = default;

    [[nodiscard]] static TileSet whole_city();
    /// From the lowest corner, `width` tiles along x and `depth` along z. What lies
    /// outside the city is left out.
    [[nodiscard]] static TileSet rectangle(const Tile& corner, std::int32_t width,
                                           std::int32_t depth);
    /// The tiles at the outer edge of the city.
    [[nodiscard]] static TileSet city_edge();
    [[nodiscard]] static TileSet from_rows(const std::array<Row, Tile::kPerSide>& rows);

    [[nodiscard]] bool contains(const Tile& tile) const {
        return (rows_[static_cast<std::size_t>(tile.z)] >> static_cast<unsigned>(tile.x) & 1U) != 0;
    }
    [[nodiscard]] bool empty() const { return *this == TileSet{}; }
    [[nodiscard]] std::size_t size() const;
    [[nodiscard]] const std::array<Row, Tile::kPerSide>& rows() const { return rows_; }

    [[nodiscard]] TileSet operator|(const TileSet& other) const;
    [[nodiscard]] TileSet operator&(const TileSet& other) const;
    /// The tiles that are not in `other`.
    [[nodiscard]] TileSet operator-(const TileSet& other) const;
    [[nodiscard]] bool operator==(const TileSet&) const = default;

    [[nodiscard]] bool includes(const TileSet& other) const { return (other - *this).empty(); }

    /// These tiles and the four neighbours of each.
    [[nodiscard]] TileSet grown() const;

    /// Those of these tiles that can be reached from `start` without leaving them.
    [[nodiscard]] TileSet reached_from(const TileSet& start) const;

    /// True when every tile can be reached from every other, side by side.
    [[nodiscard]] bool hangs_together() const;

    /// True when every tile is part of a 32 m square inside the set, the least that
    /// can be owned.
    [[nodiscard]] bool is_wide_enough() const;

    /// Calls `visit` with each tile.
    template <typename Visit>
    void for_each(Visit&& visit) const {
        for (std::int32_t z = 0; z < Tile::kPerSide; ++z) {
            for (auto row = rows_[static_cast<std::size_t>(z)]; row != 0; row &= row - 1) {
                visit(Tile{.x = std::countr_zero(row), .z = z});
            }
        }
    }

private:
    [[nodiscard]] TileSet first() const;

    std::array<Row, Tile::kPerSide> rows_{};
};

}  // namespace vw::land
