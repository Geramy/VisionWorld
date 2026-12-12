#include <VWLand/Geometry/TileSet.hpp>

#include <algorithm>

namespace vw::land {
namespace {

constexpr auto kRows = static_cast<std::size_t>(Tile::kPerSide);
constexpr auto kFullRow = ~TileSet::Row{0};

}  // namespace

TileSet TileSet::whole_city() {
    TileSet set;
    set.rows_.fill(kFullRow);
    return set;
}

TileSet TileSet::rectangle(const Tile& corner, std::int32_t width, std::int32_t depth) {
    const auto clipped = [](std::int64_t edge) {
        return static_cast<std::int32_t>(std::clamp<std::int64_t>(edge, 0, Tile::kPerSide));
    };
    const auto low_x = clipped(corner.x);
    const auto high_x = clipped(std::int64_t{corner.x} + width);
    TileSet set;
    if (low_x >= high_x) {
        return set;
    }
    const auto row = kFullRow >> static_cast<unsigned>(Tile::kPerSide - (high_x - low_x))
                                     << static_cast<unsigned>(low_x);
    for (auto z = clipped(corner.z); z < clipped(std::int64_t{corner.z} + depth); ++z) {
        set.rows_[static_cast<std::size_t>(z)] = row;
    }
    return set;
}

TileSet TileSet::city_edge() {
    return whole_city() - rectangle({.x = 1, .z = 1}, Tile::kPerSide - 2, Tile::kPerSide - 2);
}

TileSet TileSet::from_rows(const std::array<Row, Tile::kPerSide>& rows) {
    TileSet set;
    set.rows_ = rows;
    return set;
}

std::size_t TileSet::size() const {
    std::size_t count = 0;
    for (const auto row : rows_) {
        count += static_cast<std::size_t>(std::popcount(row));
    }
    return count;
}

TileSet TileSet::operator|(const TileSet& other) const {
    TileSet result;
    std::ranges::transform(rows_, other.rows_, result.rows_.begin(),
                           [](Row a, Row b) { return a | b; });
    return result;
}

TileSet TileSet::operator&(const TileSet& other) const {
    TileSet result;
    std::ranges::transform(rows_, other.rows_, result.rows_.begin(),
                           [](Row a, Row b) { return a & b; });
    return result;
}

TileSet TileSet::operator-(const TileSet& other) const {
    TileSet result;
    std::ranges::transform(rows_, other.rows_, result.rows_.begin(),
                           [](Row a, Row b) { return a & ~b; });
    return result;
}

TileSet TileSet::grown() const {
    TileSet result;
    for (std::size_t z = 0; z < kRows; ++z) {
        const auto row = rows_[z];
        result.rows_[z] = row | row << 1U | row >> 1U | (z > 0 ? rows_[z - 1] : 0) |
                          (z + 1 < kRows ? rows_[z + 1] : 0);
    }
    return result;
}

TileSet TileSet::reached_from(const TileSet& start) const {
    auto reached = start & *this;
    for (auto next = reached.grown() & *this; next != reached; next = reached.grown() & *this) {
        reached = next;
    }
    return reached;
}

TileSet TileSet::first() const {
    TileSet result;
    const auto row = std::ranges::find_if(rows_, [](Row tiles) { return tiles != 0; });
    if (row != rows_.end()) {
        result.rows_[static_cast<std::size_t>(row - rows_.begin())] = *row & -*row;
    }
    return result;
}

bool TileSet::hangs_together() const {
    return reached_from(first()) == *this;
}

bool TileSet::is_wide_enough() const {
    TileSet covered;
    for (std::size_t z = 0; z + 1 < kRows; ++z) {
        const auto both = rows_[z] & rows_[z + 1];
        const auto corners = both & both >> 1U;
        const auto squares = corners | corners << 1U;
        covered.rows_[z] |= squares;
        covered.rows_[z + 1] |= squares;
    }
    return covered == *this;
}

}  // namespace vw::land
