#pragma once

#include <VWShared/Globe/PieceId.hpp>

#include <vector>

namespace vw::globe {

/// The pieces that someone sees around them.
struct PiecesAround {
    struct Near {
        PieceId piece;
        /// From the place to the nearest point of the piece, along the ground. At most a
        /// little too small, never too large.
        double metres = 0.0;
    };

    /// All pieces of a level that come nearer to the ground below `place` than `metres`,
    /// the nearest first. Those equally near come in the order of their numbers.
    [[nodiscard]] static std::vector<Near> within(double metres, const Place& place,
                                                  std::uint8_t level);

    /// How near the piece comes to the ground below `place`.
    [[nodiscard]] static double metres_to(const PieceId& piece, const Place& place);
};

}  // namespace vw::globe
