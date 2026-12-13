#pragma once

#include <VWClientCore/Land/FarDetail.hpp>
#include <VWClientCore/Land/FarMesh.hpp>
#include <VWClientCore/Land/PieceShape.hpp>

#include <array>
#include <cstddef>
#include <cstdint>

namespace vw::client {

/// How wide the cells of each block of a far tile are. A block keeps them until the player has gone so far
/// that they may have to change, so that a picture looks at few blocks and not at thousands at once.
class FarChoice {
public:
    using Details = std::array<FarDetail::Block, FarMesh::kBlocks>;

    struct Viewer {
        PieceShape::Vector place;
        /// The whole way that they have gone so far, in metres, which only grows.
        double walked;
        /// See LandSight.
        float nearness;
    };
    /// What is drawn of a tile.
    struct Tile {
        const PieceShape& shape;
        const Details& details;
        /// Blocks further away are left out.
        float reach;
    };

    /// For other land. Nothing is known of it.
    void forget() { *this = {}; }

    /// Looks at all blocks that are new and at some that are due, and takes these from `left`. The others wait for the
    /// next picture. True when any has changed.
    bool update(const Tile& tile, const Viewer& viewer, std::size_t& left);

    /// 0 for a block that is left out.
    [[nodiscard]] const std::array<std::uint8_t, FarMesh::kBlocks>& cells() const { return cells_; }

private:
    /// Not yet looked at.
    static constexpr double kNew = -1.0;

    std::array<std::uint8_t, FarMesh::kBlocks> cells_{};
    /// When `walked` is as much, a block is due.
    std::array<double, FarMesh::kBlocks> due_ = [] {
        std::array<double, FarMesh::kBlocks> due{};
        due.fill(kNew);
        return due;
    }();
    /// The first of them.
    double next_ = kNew;
};

}  // namespace vw::client
