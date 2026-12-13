#pragma once

#include <VWNature/Planet/BitChance.hpp>
#include <VWNature/Planet/BitPacker.hpp>
#include <VWNature/Planet/BitUnpacker.hpp>
#include <VWNature/Planet/CellWays.hpp>
#include <VWNature/Planet/Rings.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::nature {

/// To which neighbour the water of each cell of land goes on. Goes band by band like
/// RingLayer.
class WaterWays {
public:
    static constexpr std::uint32_t kBands = 16;

    /// `land` holds more than 0 for land.
    static void write(BitPacker& packer, const Rings& rings, std::uint32_t band,
                      const std::vector<std::int32_t>& land, const std::vector<std::uint32_t>& below) {
        walk(rings, band, land, [&](std::uint32_t ring, std::uint32_t cell, Chances& chances) {
            const auto found = way(rings, ring, cell, below[cell]);
            std::uint32_t node = 1;
            for (auto bit = kBits - 1; bit >= 0; --bit) {
                const auto is_set = (found >> bit & 1U) != 0;
                packer.write(is_set, chances[node]);
                node = node << 1 | (is_set ? 1U : 0U);
            }
            return found;
        });
    }

    /// Leaves out the sea.
    static void read(BitUnpacker& unpacker, const Rings& rings, std::uint32_t band,
                     const std::vector<std::int32_t>& land, CellWays& below) {
        walk(rings, band, land, [&](std::uint32_t ring, std::uint32_t cell, Chances& chances) {
            std::uint32_t node = 1;
            for (auto bit = 0; bit < kBits; ++bit) {
                node = node << 1 | (unpacker.read(chances[node]) ? 1U : 0U);
            }
            const auto found = node - (1U << kBits);
            below.set(cell, target(rings, ring, cell, found));
            return found;
        });
    }

private:
    static constexpr int kBits = 5;
    /// So many cells of each of three rings can be reached.
    static constexpr std::uint32_t kAcross = 7;
    static constexpr std::uint32_t kWays = 3 * kAcross;
    /// Nowhere else.
    static constexpr std::uint32_t kStays = 31;

    using Chances = std::array<BitChance, std::size_t{1} << kBits>;

    /// Neighbours often go the same way.
    template <typename Visit>
    static void walk(const Rings& rings, std::uint32_t band, const std::vector<std::int32_t>& land,
                     Visit visit) {
        std::array<Chances, std::size_t{1} << kBits> chances{};
        for (auto ring = rings.count() * band / kBands; ring < rings.count() * (band + 1) / kBands; ++ring) {
            std::uint32_t last = kStays;
            for (auto cell = rings.first(ring); cell < rings.first(ring + 1); ++cell) {
                last = land[cell] > 0 ? visit(ring, cell, chances[last]) : kStays;
            }
        }
    }

    static std::uint32_t way(const Rings& rings, std::uint32_t ring, std::uint32_t from, std::uint32_t to) {
        for (std::uint32_t way = 0; way < kWays; ++way) {
            if (from != to && target(rings, ring, from, way) == to) {
                return way;
            }
        }
        return kStays;
    }

    static std::uint32_t target(const Rings& rings, std::uint32_t ring, std::uint32_t from, std::uint32_t way) {
        const auto beside = std::int64_t{ring} + way / kAcross - 1;
        if (way >= kWays || beside < 0 || beside >= rings.count()) {
            return from;
        }
        const auto there = static_cast<std::uint32_t>(beside);
        const std::int64_t many = rings.length(there);
        const auto place = 2 * std::int64_t{from - rings.first(ring)} + 1;
        const auto column = place * many / (2 * std::int64_t{rings.length(ring)}) + way % kAcross - kAcross / 2;
        return rings.first(there) + static_cast<std::uint32_t>((column + 2 * many) % many);
    }
};

}  // namespace vw::nature
