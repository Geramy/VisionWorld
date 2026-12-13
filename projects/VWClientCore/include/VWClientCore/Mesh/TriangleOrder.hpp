#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace vw::client {

/// In which order the triangles of a mesh are drawn. The graphics chip remembers the last few
/// points that it worked out, so triangles that share points belong together. Tools write them
/// in any order, and then most points are worked out twice. See "Linear-Speed Vertex Cache
/// Optimisation" by Tom Forsyth.
///
///     TriangleOrder::improve(std::span{corners});   // some milliseconds; may run anywhere
class TriangleOrder {
public:
    /// How many points count as remembered. No chip says how many it really has; with 12 and
    /// with 64 the people came out equally fast.
    static constexpr std::size_t kRemembered = 32;

    /// The same triangles, seen from the same side, with three `corners` each. Not for what
    /// blends with what is behind it, as there the order can be seen.
    template <std::unsigned_integral Index>
    static void improve(std::span<Index> corners) {
        const std::vector<std::uint32_t> now(corners.begin(), corners.end());
        const auto better = improved(now);
        if (worked_out(better) < worked_out(now)) {
            std::ranges::transform(better, corners.begin(), [](std::uint32_t at) { return static_cast<Index>(at); });
        }
    }

    /// How often a point is worked out when so many are remembered.
    [[nodiscard]] static std::size_t worked_out(std::span<const std::uint32_t> corners);

private:
    [[nodiscard]] static std::vector<std::uint32_t> improved(std::span<const std::uint32_t> corners);
};

}  // namespace vw::client
