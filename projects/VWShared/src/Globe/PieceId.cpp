#include <VWShared/Globe/PieceId.hpp>

#include <algorithm>
#include <cmath>

namespace vw::globe {
namespace {

// Places on a patch are counted from -1 to 1 along each side. Lines of one number are great
// circles; these numbers space them so that all cells become nearly equal. They come close
// to the tangent of an eighth of a circle times `u`, and give exactly -1, 0 and 1 for -1, 0
// and 1, so that patches meet. tan() itself differs between systems.
constexpr double kFirst = 0.2146018366025517;
constexpr double kSecond = 0.0531107;

double spread(double u) {
    const auto squared = u * u;
    return u * (1.0 - (1.0 - squared) * (kFirst + kSecond * squared));
}

double spread_slope(double u) {
    const auto squared = u * u;
    return 1.0 - kFirst + squared * (3.0 * (kFirst - kSecond) + 5.0 * kSecond * squared);
}

double gathered(double goal) {
    auto u = goal;
    // By then no digit changes any more.
    for (auto step = 0; step < 5; ++step) {
        u -= (spread(u) - goal) / spread_slope(u);
    }
    return u;
}

struct PatchSpot {
    double column = 0.0;
    double row = 0.0;
};

PatchSpot spot_on(std::uint8_t patch, const Vector& direction) {
    const auto& [middle, column, row] = PatchNet::kFrames[patch];
    const auto away = direction.dot(middle);
    return {gathered(direction.dot(column) / away), gathered(direction.dot(row) / away)};
}

std::uint8_t patch_towards(const Vector& direction) {
    std::uint8_t found = 0;
    for (std::uint8_t patch = 1; patch < PatchNet::kPatches; ++patch) {
        if (direction.dot(PatchNet::kFrames[patch].middle) >
            direction.dot(PatchNet::kFrames[found].middle)) {
            found = patch;
        }
    }
    return found;
}

Vector direction_on(std::uint8_t patch, const PatchSpot& spot) {
    const auto a = spread(spot.column);
    const auto b = spread(spot.row);
    const auto& [middle, column, row] = PatchNet::kFrames[patch];
    // Summed in this order, as patches that meet exchange the 1 and one of the others.
    const auto length = std::sqrt(1.0 + (a * a + b * b));
    return {(middle.x + (column.x * a + row.x * b)) / length,
            (middle.y + (column.y * a + row.y * b)) / length,
            (middle.z + (column.z * a + row.z * b)) / length};
}

double cells_along(const PieceId& piece) {
    return static_cast<double>(piece.per_side()) * PieceId::kCells;
}

}  // namespace

PieceId PieceId::containing(const Vector& direction, std::uint8_t level) {
    PieceId piece{.patch = patch_towards(direction), .level = level};
    const auto spot = spot_on(piece.patch, direction);
    const auto count = static_cast<double>(piece.per_side());
    const auto along = [count](double u) {
        return static_cast<std::uint32_t>(std::clamp(std::floor((u + 1.0) / 2.0 * count), 0.0, count - 1.0));
    };
    piece.column = along(spot.column);
    piece.row = along(spot.row);
    return piece;
}

PieceId::Spot PieceId::spot_of(const Vector& direction) const {
    const auto spot = spot_on(patch, direction);
    const auto cells = cells_along(*this);
    return {(spot.column + 1.0) / 2.0 * cells - static_cast<double>(column) * kCells,
            (spot.row + 1.0) / 2.0 * cells - static_cast<double>(row) * kCells};
}

Vector PieceId::direction_at(std::uint32_t at_column, std::uint32_t at_row) const {
    return direction_at(Spot{static_cast<double>(at_column), static_cast<double>(at_row)});
}

Vector PieceId::direction_at(const Spot& spot) const {
    const auto cells = cells_along(*this);
    // Whole cells stay exact here: their number is a power of two.
    const auto along = [cells](std::uint32_t piece, double cell) {
        return (2.0 * (static_cast<double>(piece) * kCells + cell) - cells) / cells;
    };
    return direction_on(patch, {along(column, spot.column), along(row, spot.row)});
}

PieceId PieceId::beyond(PatchNet::Side side) const {
    const auto [columns, rows] = PatchNet::way_out(side);
    const std::int64_t count = per_side();
    const auto next_column = std::int64_t{column} + columns;
    const auto next_row = std::int64_t{row} + rows;
    const auto is_inside = [count](std::int64_t number) { return number >= 0 && number < count; };
    auto next = *this;
    if (is_inside(next_column) && is_inside(next_row)) {
        next.column = static_cast<std::uint32_t>(next_column);
        next.row = static_cast<std::uint32_t>(next_row);
        return next;
    }
    // In halves of pieces from the middle of the patch, so that turning stays exact.
    const auto [patch_beyond, quarters] = PatchNet::beyond(patch, side);
    const auto [from_column, from_row] =
        PatchNet::turned(quarters, 2 * next_column + 1 - count - 2 * count * columns,
                         2 * next_row + 1 - count - 2 * count * rows);
    next.patch = patch_beyond;
    next.column = static_cast<std::uint32_t>((from_column + count - 1) / 2);
    next.row = static_cast<std::uint32_t>((from_row + count - 1) / 2);
    return next;
}

std::array<PieceId, 4> PieceId::neighbours() const {
    return {beyond(PatchNet::kSides[0]), beyond(PatchNet::kSides[1]), beyond(PatchNet::kSides[2]),
            beyond(PatchNet::kSides[3])};
}

PieceId PieceId::within(std::uint8_t coarser_level) const {
    const auto steps = level - coarser_level;
    return {patch, coarser_level, column >> steps, row >> steps};
}

double PieceId::cell_metres() const {
    // The surface, 4 pi r^2, shared by all cells.
    const auto area = 4.0 * 3.14159265358979323846 * Ball::kRadiusMetres * Ball::kRadiusMetres /
                      (PatchNet::kPatches * cells_along(*this) * cells_along(*this));
    return std::sqrt(area);
}

}  // namespace vw::globe
