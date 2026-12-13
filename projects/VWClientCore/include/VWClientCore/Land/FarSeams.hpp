#pragma once

#include <VWClientCore/Land/FarMesh.hpp>

#include <array>
#include <cstddef>
#include <cstdint>

namespace vw::client {

/// Where the blocks of a far tile meet each other and other land. Between blocks with other cells the finer one leaves
/// out the points that the wider one does not have, so there is no gap; FarLand.metal does that. Where the cells beside
/// a block are not known, a skirt hangs down.
class FarSeams {
public:
    /// What lies beside a block, if not the width of its cells.
    enum Beside : std::uint8_t {
        /// Nothing that is drawn.
        Nothing = 0,
        /// Land of another kind, whose heights are nearly the same.
        Other = 0xFE,
        /// Finer land, which may lie many metres lower.
        Finer = 0xFF,
    };
    enum class Side : std::uint8_t { LowZ, HighZ, LowX, HighX };

    /// With one line of blocks of the next tiles all around.
    static constexpr std::size_t kPerSide = FarMesh::kBlocksPerSide + 2;
    using Table = std::uint8_t[kPerSide * kPerSide];

    [[nodiscard]] static constexpr bool is_drawn(std::uint8_t cell) { return cell != Nothing && cell < Other; }

    struct Skirt {
        std::uint8_t block;
        std::uint8_t cell;
        Side side;
        /// Beside finer land.
        bool is_deep;
    };

    [[nodiscard]] static constexpr std::size_t place_of(std::size_t block) {
        return (block / FarMesh::kBlocksPerSide + 1) * kPerSide + block % FarMesh::kBlocksPerSide + 1;
    }
    /// The places in the table beside block `i` of a side of the tile: within the tile, and in the next one.
    struct Pair {
        std::size_t within;
        std::size_t beyond;
    };
    [[nodiscard]] static constexpr Pair pair_at(Side side, std::size_t i) {
        constexpr auto kLast = kPerSide - 1;
        switch (side) {
            case Side::LowZ: return {kPerSide + i + 1, i + 1};
            case Side::HighZ: return {(kLast - 1) * kPerSide + i + 1, kLast * kPerSide + i + 1};
            case Side::LowX: return {(i + 1) * kPerSide + 1, (i + 1) * kPerSide};
            case Side::HighX: return {(i + 1) * kPerSide + kLast - 1, (i + 1) * kPerSide + kLast};
        }
        return {};
    }
    [[nodiscard]] static constexpr Side opposite(Side side) {
        return static_cast<Side>(static_cast<std::uint8_t>(side) ^ 1U);
    }

    /// Calls `take(skirt)` for each that is needed.
    template <typename Take>
    static void each_skirt(const Table& table, const Take& take) {
        for (std::size_t block = 0; block < FarMesh::kBlocks; ++block) {
            const auto here = place_of(block);
            const auto cell = table[here];
            if (!is_drawn(cell)) {
                continue;
            }
            constexpr auto kRow = static_cast<std::ptrdiff_t>(kPerSide);
            constexpr std::array<std::ptrdiff_t, 4> kSteps{-kRow, kRow, -1, 1};
            for (std::size_t side = 0; side < kSteps.size(); ++side) {
                const auto beside = table[static_cast<std::size_t>(static_cast<std::ptrdiff_t>(here) + kSteps[side])];
                if (beside >= Other) {
                    take(Skirt{static_cast<std::uint8_t>(block), cell, static_cast<Side>(side), beside == Finer});
                }
            }
        }
    }
};

}  // namespace vw::client
