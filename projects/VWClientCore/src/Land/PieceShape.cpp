#include <VWClientCore/Land/PieceShape.hpp>

#include <VWShared/Globe/Ball.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {

PieceShape PieceShape::flat(const Vector& corner, double metres) {
    PieceShape shape;
    shape.corner = corner;
    shape.column = {metres, 0.0, 0.0};
    shape.row = {0.0, 0.0, metres};
    return shape;
}

PieceShape PieceShape::on_planet(const globe::PieceId& piece, const globe::LocalFrame& frame) {
    const auto origin = frame.origin().from_centre();
    const auto up_at = [&](std::uint32_t at_column, std::uint32_t at_row) {
        return piece.direction_at(at_column, at_row);
    };
    const auto ground_at = [&](const Vector& up) {
        return frame.turn_from(up * globe::Ball::kRadiusMetres - origin);
    };
    constexpr auto kEnd = globe::PieceId::kCells;
    const auto up_corner = up_at(0, 0);
    const auto up_column_end = up_at(kEnd, 0);
    const auto up_row_end = up_at(0, kEnd);

    PieceShape shape;
    shape.corner = ground_at(up_corner);
    const auto column_end = ground_at(up_column_end) - shape.corner;
    const auto row_end = ground_at(up_row_end) - shape.corner;
    const auto column_middle = ground_at(up_at(kEnd / 2, 0)) - shape.corner;
    const auto row_middle = ground_at(up_at(0, kEnd / 2)) - shape.corner;
    // The curves through the two ends of a side and its middle.
    shape.column = column_middle * 4.0 - column_end;
    shape.row = row_middle * 4.0 - row_end;
    shape.column_bend = column_end * 2.0 - column_middle * 4.0;
    shape.row_bend = row_end * 2.0 - row_middle * 4.0;
    shape.twist = ground_at(up_at(kEnd, kEnd)) - shape.corner - column_end - row_end;
    shape.up = frame.turn_from(up_corner);
    shape.up_column = frame.turn_from(up_column_end - up_corner);
    shape.up_row = frame.turn_from(up_row_end - up_corner);
    return shape;
}

PieceShape PieceShape::part(double column_share, double row_share, double size) const {
    PieceShape part;
    part.corner = at(column_share, row_share, 0.0);
    part.column = (column + column_bend * (2.0 * column_share) + twist * row_share) * size;
    part.row = (row + row_bend * (2.0 * row_share) + twist * column_share) * size;
    part.column_bend = column_bend * (size * size);
    part.row_bend = row_bend * (size * size);
    part.twist = twist * (size * size);
    part.up = up + up_column * column_share + up_row * row_share;
    part.up_column = up_column * size;
    part.up_row = up_row * size;
    return part;
}

double PieceShape::distance_from(const Vector& place) const {
    // Seen from above as a parallelogram, which is close enough for choosing details.
    const auto from = place - corner;
    const auto area = column.x * row.z - column.z * row.x;
    const auto a = (from.x * row.z - from.z * row.x) / area;
    const auto b = (column.x * from.z - column.z * from.x) / area;
    if (a >= 0.0 && a <= 1.0 && b >= 0.0 && b <= 1.0) {
        return 0.0;
    }
    const auto to_side = [&](const Vector& begin, const Vector& along) {
        const auto x = from.x - begin.x;
        const auto z = from.z - begin.z;
        const auto share = std::clamp(
            (x * along.x + z * along.z) / (along.x * along.x + along.z * along.z), 0.0, 1.0);
        return std::hypot(x - along.x * share, z - along.z * share);
    };
    return std::min(
        {to_side({}, column), to_side({}, row), to_side(row, column), to_side(column, row)});
}

PieceShape::Box PieceShape::box(double lowest, double highest) const {
    Box box{at(0.0, 0.0, lowest), at(0.0, 0.0, lowest)};
    for (const auto a : {0.0, 1.0}) {
        for (const auto b : {0.0, 1.0}) {
            for (const auto height : {lowest, highest}) {
                const auto point = at(a, b, height);
                box.low = {std::min(box.low.x, point.x), std::min(box.low.y, point.y),
                           std::min(box.low.z, point.z)};
                box.high = {std::max(box.high.x, point.x), std::max(box.high.y, point.y),
                            std::max(box.high.z, point.z)};
            }
        }
    }
    // Between its corners the ground can stand out by a part of what it bends.
    const auto bulge = [&](double Vector::*axis) {
        return (std::abs(column_bend.*axis) + std::abs(row_bend.*axis) + std::abs(twist.*axis)) /
               4.0;
    };
    const Vector more{bulge(&Vector::x), bulge(&Vector::y), bulge(&Vector::z)};
    return {box.low - more, box.high + more};
}

}  // namespace vw::client
