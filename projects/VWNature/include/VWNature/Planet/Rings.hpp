#pragma once

#include <VWShared/Globe/Vector.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::nature {

/// Parts the planet into cells of nearly the same size: rings around its axis from the north
/// pole to the south pole, each with as many cells as fit. No place has a seam or a corner.
class Rings {
public:
    /// `quarter` cells lie between a pole and the equator.
    explicit Rings(std::uint32_t quarter);

    [[nodiscard]] std::uint32_t quarter() const { return count() / 2; }
    [[nodiscard]] std::uint32_t count() const { return static_cast<std::uint32_t>(first_.size() - 1); }
    [[nodiscard]] std::uint32_t cells() const { return first_.back(); }
    /// The first cell of a ring lies east of longitude 0, the others follow to the east.
    [[nodiscard]] std::uint32_t first(std::uint32_t ring) const { return first_[ring]; }
    [[nodiscard]] std::uint32_t length(std::uint32_t ring) const {
        return first_[ring + 1] - first_[ring];
    }
    [[nodiscard]] std::uint32_t ring_of(std::uint32_t cell) const;

    /// Calls `act` for the cells of the ring and of the two beside it that are up to
    /// `reach` cells east or west. Rings around a pole come with less.
    template <typename Act>
    void for_each_beside(std::uint32_t cell, std::uint32_t reach, const Act& act) const {
        const auto ring = ring_of(cell);
        const auto place = 2 * std::uint64_t{cell - first(ring)} + 1;
        for (auto there = ring - std::min(ring, 1U); there <= std::min(ring + 1, count() - 1); ++there) {
            const auto many = length(there);
            const auto column = static_cast<std::uint32_t>(place * many / (2 * std::uint64_t{length(ring)}));
            const auto wide = std::min(2 * reach + 1, many);
            for (std::uint32_t i = 0; i < wide; ++i) {
                const auto other = first(there) + (column + many - wide / 2 + i) % many;
                if (other != cell) {
                    act(other);
                }
            }
        }
    }

    /// Towards the middle of a cell, with length 1.
    [[nodiscard]] globe::Vector direction_of(std::uint32_t cell) const;

    /// Which cells count how much at a place between them: four of each of the four nearest
    /// rings.
    struct Blend {
        /// Goes through the value of every cell without edges, and never beyond the values
        /// between which a place lies, so that no sea comes up beside steep slopes.
        template <typename Value>
        [[nodiscard]] double of(const std::vector<Value>& values) const {
            std::array<double, 4> rings{};
            for (std::size_t ring = 0; ring < 4; ++ring) {
                const auto value = [&](std::size_t i) {
                    return static_cast<double>(values[cells[ring][i]]);
                };
                rings[ring] = held({value(0), value(1), value(2), value(3)}, along[ring]);
            }
            return held(rings, down);
        }

        std::array<std::array<std::uint32_t, 4>, 4> cells{};
        /// The weights of the cells of each ring, and then those of the rings.
        std::array<std::array<double, 4>, 4> along{};
        std::array<double, 4> down{};

    private:
        [[nodiscard]] static double held(const std::array<double, 4>& values,
                                         const std::array<double, 4>& weights) {
            const auto sum = values[0] * weights[0] + values[1] * weights[1] +
                             values[2] * weights[2] + values[3] * weights[3];
            return std::clamp(sum, std::min(values[1], values[2]), std::max(values[1], values[2]));
        }
    };

    /// The direction may have any length but 0.
    [[nodiscard]] Blend around(const globe::Vector& direction) const;

private:
    std::vector<std::uint32_t> first_;
};

}  // namespace vw::nature
