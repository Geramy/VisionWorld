#pragma once

#include <VWShared/Globe/PatchNet.hpp>
#include <VWShared/Globe/Place.hpp>

#include <array>
#include <compare>
#include <cstddef>
#include <cstdint>

namespace vw::globe {

/// Which piece of the planet's surface, for keeping and sending its heights. Pieces are
/// drawers and nothing else: distances, walking, borders and land that people own never ask
/// in which one a place lies, and another division could take the place of this one.
///
/// A piece has four straight sides. At level 0 six of them cover the planet, and each
/// level cuts every piece into four. On a side lie the same points for both of its pieces.
struct PieceId {
    /// Cells along each side of a piece, on every level. Their corners have heights.
    static constexpr std::uint32_t kCells = 128;
    /// The finest one, with cells of 0.76 to 1.08 m.
    static constexpr std::uint8_t kFinest = 14;

    /// A place in a piece, counted in cells from where its columns and rows begin.
    struct Spot {
        double column = 0.0;
        double row = 0.0;
    };

    /// The piece under or above something that lies in `direction` from the centre. The
    /// direction may have any length but 0. On a side it is one of the two.
    [[nodiscard]] static PieceId containing(const Vector& direction, std::uint8_t level);
    /// Where in this piece that is. Goes on a little beyond the sides.
    [[nodiscard]] Spot spot_of(const Vector& direction) const;

    /// The direction of a corner of the cells from the centre, with length 1.
    [[nodiscard]] Vector direction_at(std::uint32_t column, std::uint32_t row) const;
    /// The same anywhere in the piece.
    [[nodiscard]] Vector direction_at(const Spot& spot) const;

    /// The piece on the other side of one side, of the same level.
    [[nodiscard]] PieceId beyond(PatchNet::Side side) const;
    [[nodiscard]] std::array<PieceId, 4> neighbours() const;

    /// The piece of a coarser or the same level that this one is a part of.
    [[nodiscard]] PieceId within(std::uint8_t coarser_level) const;

    /// How many pieces lie along one side of a patch on this level.
    [[nodiscard]] std::uint32_t per_side() const { return std::uint32_t{1} << level; }
    /// Of the cells of this level, on average over the planet.
    [[nodiscard]] double cell_metres() const;
    [[nodiscard]] bool is_valid() const {
        return patch < PatchNet::kPatches && level <= kFinest && column < per_side() && row < per_side();
    }

    [[nodiscard]] auto operator<=>(const PieceId&) const = default;

    std::uint8_t patch = 0;
    std::uint8_t level = 0;
    std::uint32_t column = 0;
    std::uint32_t row = 0;
};

}  // namespace vw::globe
