#pragma once

#include <VWShared/Globe/LocalFrame.hpp>
#include <VWShared/Globe/PieceId.hpp>
#include <VWShared/Globe/Vector.hpp>

#include <utility>

namespace vw::client {

/// How a piece of land lies in what the player sees: where the points of its grid are, which
/// may bend with the planet and need not have right angles. Everything that shows land asks
/// this, and knows nothing else about places. Along each side of the piece, places in it
/// are counted from 0 to 1.
struct PieceShape {
    using Vector = globe::Vector;

    /// A flat square whose sides follow x and z.
    [[nodiscard]] static PieceShape flat(const Vector& corner, double metres);

    /// A piece of the planet, seen in this frame. It is exact at the corners and bends as the
    /// ground does between them.
    [[nodiscard]] static PieceShape on_planet(const globe::PieceId& piece,
                                              const globe::LocalFrame& frame);

    /// `height` metres above height 0. Vertex shaders do the same, see LandPiece.h.
    [[nodiscard]] Vector at(double column_share, double row_share, double height) const {
        const auto& a = column_share;
        const auto& b = row_share;
        return corner + (column + column_bend * a + twist * b) * a + (row + row_bend * b) * b +
               (up + up_column * a + up_row * b) * height;
    }

    /// The part of this piece that begins at these shares and is so large.
    [[nodiscard]] PieceShape part(double column_share, double row_share, double size) const;

    /// How far it is from a place to the piece, along x and z.
    [[nodiscard]] double distance_from(const Vector& place) const;

    struct Box {
        Vector low;
        Vector high;
    };
    /// Around all of the piece between two heights.
    [[nodiscard]] Box box(double lowest, double highest) const;

    Vector corner;
    /// Along the columns and the rows, from one side to the other.
    Vector column;
    Vector row;
    /// What is added to that times the share squared, or times both shares.
    Vector column_bend;
    Vector row_bend;
    Vector twist;
    /// Away from the middle of the planet, at the corner, and what is added on the way.
    Vector up{0.0, 1.0, 0.0};
    Vector up_column;
    Vector up_row;
};

}  // namespace vw::client
