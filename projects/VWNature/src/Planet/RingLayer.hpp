#pragma once

#include <VWNature/Planet/NumberCode.hpp>
#include <VWNature/Planet/Rings.hpp>

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace vw::nature {

/// One whole number for each cell of the rings. Only how far it is from what the cells to
/// the west and to the north let expect is written. Goes band by band, each a number of rings
/// that can be read without the others.
struct RingLayer {
    static constexpr std::uint32_t kBands = 16;

    static void write(BitPacker& packer, const Rings& rings, std::uint32_t band,
                      const std::vector<std::int32_t>& values) {
        NumberCode code;
        walk(rings, band, values, [&](std::uint32_t cell, std::int32_t expected, std::size_t kind) {
            code.write(packer, values[cell] - expected, kind);
        });
    }

    static void read(BitUnpacker& unpacker, const Rings& rings, std::uint32_t band,
                     std::vector<std::int32_t>& values) {
        NumberCode code;
        walk(rings, band, values, [&](std::uint32_t cell, std::int32_t expected, std::size_t kind) {
            values[cell] = expected + code.read(unpacker, kind);
        });
    }

private:
    /// At most 7.
    static std::size_t digits_of(std::int32_t number) {
        const auto digits = std::bit_width(static_cast<std::uint32_t>(std::abs(number)));
        return static_cast<std::size_t>(std::min(7, digits));
    }

    /// Visits every cell after its neighbours to the west and to the north.
    template <typename Visit>
    static void walk(const Rings& rings, std::uint32_t band, const std::vector<std::int32_t>& values, Visit visit) {
        const auto top = rings.count() * band / kBands;
        for (auto ring = top; ring < rings.count() * (band + 1) / kBands; ++ring) {
            const auto first = rings.first(ring);
            const auto length = rings.length(ring);
            const auto above = ring > top ? ring - 1 : top;
            const auto north_of = [&](std::uint32_t cell) {
                const auto there = std::uint64_t{cell} * rings.length(above) / length;
                return values[rings.first(above) + there];
            };
            std::size_t last_step = 0;
            for (std::uint32_t i = 0; i < length; ++i) {
                const auto north = ring > top ? north_of(i) : 0;
                const auto west = i > 0 ? values[first + i - 1] : north;
                const auto corner = ring > top && i > 0 ? north_of(i - 1) : north;
                // The slope goes on, but not beyond both neighbours.
                const auto [low, high] = std::minmax(west, north);
                const auto expected = std::clamp(west + north - corner, low, high);
                const auto spread = std::max(std::abs(west - corner), std::abs(north - corner));
                const auto kind = digits_of(spread);
                visit(first + i, expected, kind * 8 + last_step);
                last_step = digits_of(values[first + i] - expected);
            }
        }
    }
};

}  // namespace vw::nature
