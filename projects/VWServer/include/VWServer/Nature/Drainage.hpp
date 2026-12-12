#pragma once

#include <VWServer/Nature/Relief.hpp>

#include <cstdint>
#include <vector>

namespace vw::server {

/// The way of all water over the land: from every cell to a lower one, and in the end
/// into the sea or a lake at its height.
class Drainage {
public:
    /// Fills every hollow without a way out first, so that water never stops.
    explicit Drainage(Relief& relief);

    /// All cells of land, each after the one below it.
    [[nodiscard]] const std::vector<std::uint32_t>& upwards() const { return upwards_; }
    /// Where the water of a cell of land goes. Always lower, or sea.
    [[nodiscard]] std::uint32_t below(std::uint32_t cell) const { return below_[cell]; }
    /// Square metres of land whose water comes through this cell, more where it rains much.
    [[nodiscard]] float water(std::uint32_t cell) const { return water_[cell]; }

private:
    static constexpr std::uint32_t kNowhere = 0xFFFF'FFFF;

    void fill_hollows(Relief& relief) const;
    /// False when water gets stuck somewhere.
    bool find_ways(const Relief& relief);
    void sort_upwards(const Relief& relief);
    void gather_water(const Relief& relief);

    std::vector<std::uint32_t> upwards_;
    std::vector<std::uint32_t> below_;
    std::vector<float> water_;
};

}  // namespace vw::server
