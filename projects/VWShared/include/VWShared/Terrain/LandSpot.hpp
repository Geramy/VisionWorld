#pragma once

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Globe/PieceId.hpp>

#include <cstdint>

namespace vw {

/// Where a place lies in the land below or above it: in which piece, and how many of its
/// cells from where the columns and rows begin. Cells of the finest land are about a metre.
struct LandSpot {
    [[nodiscard]] static LandSpot at(const wire::WorldPosition& position,
                                     std::uint8_t level = globe::PieceId::kFinest) {
        const auto direction = place_of(position).from_centre();
        const auto piece = globe::PieceId::containing(direction, level);
        const auto spot = piece.spot_of(direction);
        return {piece, static_cast<float>(spot.column), static_cast<float>(spot.row)};
    }

    globe::PieceId piece;
    float column = 0.0F;
    float row = 0.0F;
};

/// At the level of the sea.
[[nodiscard]] inline wire::WorldPosition middle_of(const globe::PieceId& piece) {
    constexpr auto kHalf = globe::PieceId::kCells / 2;
    return position_of(globe::Place::above(piece.direction_at(kHalf, kHalf), 0.0));
}

}  // namespace vw
