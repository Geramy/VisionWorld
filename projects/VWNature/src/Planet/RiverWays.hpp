#pragma once

#include <VWNature/Planet/Rings.hpp>

#include <cstdint>

namespace vw::nature {

/// To which neighbour a river goes on, as a small number.
struct RiverWays {
    static constexpr int kBits = 5;
    static constexpr std::uint32_t kNone = 31;

    /// kNone if the cells are no neighbours.
    [[nodiscard]] static std::uint32_t way(const Rings& rings, std::uint32_t from, std::uint32_t to) {
        for (std::uint32_t way = 0; way < kWays; ++way) {
            if (from != to && target(rings, from, way) == to) {
                return way;
            }
        }
        return kNone;
    }

    [[nodiscard]] static std::uint32_t target(const Rings& rings, std::uint32_t from, std::uint32_t way) {
        const auto ring = rings.ring_of(from);
        const auto beside = static_cast<std::int64_t>(ring) + way / kAcross - 1;
        if (way >= kWays || beside < 0 || beside >= rings.count()) {
            return from;
        }
        const auto there = static_cast<std::uint32_t>(beside);
        const std::int64_t many = rings.length(there);
        const auto middle = (2 * std::int64_t{from - rings.first(ring)} + 1) * many / (2 * std::int64_t{rings.length(ring)});
        const auto column = middle + way % kAcross - kAcross / 2;
        return rings.first(there) + static_cast<std::uint32_t>((column + 2 * many) % many);
    }

private:
    static constexpr std::uint32_t kAcross = 7;
    static constexpr std::uint32_t kWays = 3 * kAcross;
};

}  // namespace vw::nature
