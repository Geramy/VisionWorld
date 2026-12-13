#pragma once

#include <VWShared/Globe/PieceId.hpp>

#include <vector>

namespace vw {

/// Which land someone has in its finest form. The land beyond is seen as tiles; see
/// OverviewTile.
class LandSight {
public:
    /// From the piece that they are in.
    static constexpr double kMetres = 500.0;
    /// They keep land for a little further than they see, so that walking to and fro over an
    /// edge brings nothing again.
    static constexpr double kKeptMetres = 640.0;

    /// Around someone in `middle`, the nearest first.
    [[nodiscard]] static std::vector<globe::PieceId> around(const globe::PieceId& middle);
    [[nodiscard]] static bool keeps(const globe::PieceId& piece, const globe::PieceId& middle);
};

}  // namespace vw
