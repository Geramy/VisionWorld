#include <VWShared/Terrain/HeightCodec.hpp>

#include <VWShared/Terrain/BitReader.hpp>
#include <VWShared/Terrain/BitWriter.hpp>
#include <VWShared/Terrain/RiceCode.hpp>
#include <VWShared/Terrain/TerrainChunk.hpp>

#include <algorithm>
#include <array>
#include <cstddef>

namespace vw {
namespace {

constexpr auto kSide = TerrainChunk::kSamplesPerSide;
constexpr auto kHighest = TerrainChunk::kMaxHeightCentimetres;

/// No honest error is larger.
constexpr std::uint32_t kLargestCode = 8U * kHighest;

/// The height that continues the slope of the three neighbours already known.
std::int32_t guess(std::span<const std::int32_t> heights, std::size_t index) {
    const auto has_left = index % kSide != 0;
    if (index < kSide) {
        return has_left ? heights[index - 1] : 0;
    }
    const auto above = heights[index - kSide];
    return has_left ? heights[index - 1] + above - heights[index - kSide - 1] : above;
}

}  // namespace

ByteBuffer HeightCodec::pack(std::span<const std::int32_t> heights) {
    BitWriter writer;
    std::array<std::uint32_t, kSide> row;
    for (std::size_t start = 0; start < heights.size(); start += kSide) {
        for (std::size_t column = 0; column < kSide; ++column) {
            row[column] = RiceCode::folded(heights[start + column] - guess(heights, start + column));
        }
        const auto code = RiceCode::best_for(row);
        code.write_start(writer);
        for (const auto value : row) {
            code.write(writer, value);
        }
    }
    return writer.take();
}

std::optional<std::vector<std::int32_t>> HeightCodec::unpack(ByteView bytes) {
    BitReader reader{bytes};
    std::vector<std::int32_t> heights(TerrainChunk::kSampleCount);
    auto row = std::optional<RiceCode>{};
    for (std::size_t index = 0; index < heights.size(); ++index) {
        if (index % kSide == 0) {
            row = RiceCode::read_start(reader);
            if (!row) {
                return std::nullopt;
            }
        }
        const auto code = row->read(reader, kLargestCode);
        if (!code) {
            return std::nullopt;
        }
        // Both are far too small to overflow.
        heights[index] = guess(heights, index) + RiceCode::unfolded(*code);
        if (heights[index] < -kHighest || heights[index] > kHighest) {
            return std::nullopt;
        }
    }
    return reader.is_finished() ? std::optional{std::move(heights)} : std::nullopt;
}

}  // namespace vw
