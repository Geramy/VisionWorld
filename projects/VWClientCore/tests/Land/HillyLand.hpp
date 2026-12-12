#pragma once

#include <VWShared/Terrain/TerrainMap.hpp>

#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

namespace vw::client {

/// Uneven land for tests: hills, cliffs and bumps on every metre.
class HillyLand {
public:
    /// Chunks from 0 up to `columns` and `rows`.
    [[nodiscard]] static TerrainMap chunks(std::int64_t columns, std::int64_t rows) {
        TerrainMap land;
        for (std::int64_t z = 0; z < rows; ++z) {
            for (std::int64_t x = 0; x < columns; ++x) {
                land.put(chunk({x, z}));
            }
        }
        return land;
    }

    [[nodiscard]] static std::shared_ptr<const TerrainChunk> chunk(const TerrainChunkId& id) {
        constexpr auto kSide = static_cast<std::int64_t>(TerrainChunk::kSamplesPerSide);
        std::vector<std::int32_t> heights;
        for (std::int64_t z = 0; z < kSide; ++z) {
            for (std::int64_t x = 0; x < kSide; ++x) {
                heights.push_back(centimetres(id.x * (kSide - 1) + x, id.z * (kSide - 1) + z));
            }
        }
        return std::make_shared<const TerrainChunk>(id, 1, std::move(heights));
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
