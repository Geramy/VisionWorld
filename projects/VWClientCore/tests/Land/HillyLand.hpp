#pragma once

#include <VWShared/Terrain/TerrainMap.hpp>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

namespace vw::client {

/// Uneven land for tests: hills, cliffs and bumps on every metre.
class HillyLand {
public:
    /// Pieces that lie side by side, counted along their columns and rows.
    [[nodiscard]] static globe::PieceId piece(std::uint32_t column, std::uint32_t row) {
        return {.patch = 2, .level = globe::PieceId::kFinest, .column = 5'000 + column, .row = 9'000 + row};
    }
    /// The pieces from 0 up to `columns` and `rows`.
    [[nodiscard]] static TerrainMap chunks(std::uint32_t columns, std::uint32_t rows) {
        TerrainMap land;
        for (std::uint32_t row = 0; row < rows; ++row) {
            for (std::uint32_t column = 0; column < columns; ++column) {
                land.put(chunk(piece(column, row)));
            }
        }
        return land;
    }

    [[nodiscard]] static std::shared_ptr<const TerrainChunk> chunk(const globe::PieceId& id) {
        constexpr auto kCells = std::int64_t{globe::PieceId::kCells};
        std::vector<std::int32_t> heights;
        for (std::int64_t z = 0; z <= kCells; ++z) {
            for (std::int64_t x = 0; x <= kCells; ++x) {
                heights.push_back(centimetres(id.column * kCells + x, id.row * kCells + z));
            }
        }
        return std::make_shared<const TerrainChunk>(id, 1, std::move(heights));
    }

    /// Water everywhere in a piece, at another height at each of its points.
    [[nodiscard]] static std::shared_ptr<const WaterSheet> river() {
        constexpr auto kSide = TerrainChunk::kWaterSamplesPerSide;
        std::vector<std::int32_t> levels;
        for (std::size_t i = 0; i < kSide * kSide; ++i) {
            levels.push_back(static_cast<std::int32_t>(500 + i % kSide * 7 + i / kSide * 11 + i % 5));
        }
        return std::make_shared<const WaterSheet>(kSide, std::move(levels));
    }

private:
    static std::int32_t centimetres(std::int64_t x, std::int64_t z) {
        const auto hills = 3000.0 * std::sin(static_cast<double>(x) * 0.07) *
                           std::cos(static_cast<double>(z) * 0.05);
        const auto bumps = (x * 37 + z * 91) % 53;
        return static_cast<std::int32_t>(hills) + static_cast<std::int32_t>(bumps);
    }
};

}  // namespace vw::client
