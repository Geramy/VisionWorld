#include <VWShared/Terrain/HeightCodec.hpp>

#include <VWShared/Terrain/BitReader.hpp>
#include <VWShared/Terrain/BitWriter.hpp>
#include <VWShared/Terrain/TerrainChunk.hpp>

#include <algorithm>
#include <array>
#include <cstddef>

namespace vw {
namespace {

constexpr auto kSide = TerrainChunk::kSamplesPerSide;
constexpr auto kHighest = TerrainChunk::kMaxHeightCentimetres;

/// A Rice code writes the low `k` bits as they are, and the rest as so many ones
/// and a zero.
constexpr unsigned kBitsForK = 5;
constexpr unsigned kLargestK = 24;

/// The height that continues the slope of the three neighbours already known.
std::int32_t guess(std::span<const std::int32_t> heights, std::size_t index) {
    const auto has_left = index % kSide != 0;
    if (index < kSide) {
        return has_left ? heights[index - 1] : 0;
    }
    const auto above = heights[index - kSide];
    return has_left ? heights[index - 1] + above - heights[index - kSide - 1] : above;
}

/// Small numbers for small errors, whatever their sign.
std::uint32_t fold(std::int32_t error) {
    return (static_cast<std::uint32_t>(error) << 1) ^ static_cast<std::uint32_t>(error >> 31);
}

std::int32_t unfold(std::uint32_t folded) {
    return static_cast<std::int32_t>(folded >> 1) ^ -static_cast<std::int32_t>(folded & 1);
}

unsigned best_k(std::span<const std::uint32_t> row) {
    unsigned best = 0;
    auto fewest = UINT64_MAX;
    for (unsigned k = 0; k <= kLargestK; ++k) {
        std::uint64_t bits = row.size() * (k + 1);
        for (const auto value : row) {
            bits += value >> k;
        }
        if (bits >= fewest) {
            break;
        }
        fewest = bits;
        best = k;
    }
    return best;
}

void write_code(BitWriter& writer, std::uint32_t value, unsigned k) {
    auto ones = value >> k;
    for (; ones >= 16; ones -= 16) {
        writer.write(0xFFFF, 16);
    }
    writer.write((1U << ones) - 1, ones + 1);
    writer.write(value, k);
}

/// Empty when the bytes end early or the value is larger than any honest one.
std::optional<std::uint32_t> read_code(BitReader& reader, unsigned k) {
    constexpr std::uint64_t kLargestValue = 8ULL * kHighest;
    const auto ones = reader.read_ones();
    const auto rest = reader.read(k);
    if (!ones || !rest || *ones > (kLargestValue >> k)) {
        return std::nullopt;
    }
    return static_cast<std::uint32_t>(*ones << k) | *rest;
}

}  // namespace

ByteBuffer HeightCodec::pack(std::span<const std::int32_t> heights) {
    BitWriter writer;
    std::array<std::uint32_t, kSide> row;
    for (std::size_t start = 0; start < heights.size(); start += kSide) {
        for (std::size_t column = 0; column < kSide; ++column) {
            row[column] = fold(heights[start + column] - guess(heights, start + column));
        }
        const auto k = best_k(row);
        writer.write(k, kBitsForK);
        for (const auto value : row) {
            write_code(writer, value, k);
        }
    }
    return writer.take();
}

std::optional<std::vector<std::int32_t>> HeightCodec::unpack(ByteView bytes) {
    BitReader reader{bytes};
    std::vector<std::int32_t> heights(TerrainChunk::kSampleCount);
    auto k = std::optional<std::uint32_t>{};
    for (std::size_t index = 0; index < heights.size(); ++index) {
        if (index % kSide == 0) {
            k = reader.read(kBitsForK);
            if (!k || *k > kLargestK) {
                return std::nullopt;
            }
        }
        const auto code = read_code(reader, *k);
        if (!code) {
            return std::nullopt;
        }
        // Both are far too small to overflow.
        heights[index] = guess(heights, index) + unfold(*code);
        if (heights[index] < -kHighest || heights[index] > kHighest) {
            return std::nullopt;
        }
    }
    return reader.is_finished() ? std::optional{std::move(heights)} : std::nullopt;
}

}  // namespace vw
