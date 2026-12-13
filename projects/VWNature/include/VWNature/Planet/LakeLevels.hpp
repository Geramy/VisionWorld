#pragma once

#include <VWNature/Planet/PlanetPlan.hpp>

#include <array>
#include <cstdint>
#include <vector>

namespace vw::nature {

/// How high the water of every lake lies. The plan has a depth for each cell in whole metres,
/// but a lake has one level.
class LakeLevels {
public:
    explicit LakeLevels(const PlanetPlan& plan);

    /// Metres above the sea, or 0 for a cell without a lake.
    [[nodiscard]] double at(std::uint32_t cell) const { return static_cast<double>(levels_[cell]); }

    /// A place between four cells.
    struct Shore {
        /// Of the lake there, or 0 for the sea.
        double level = 0.0;
        /// The ground, with a rim where the plan would let the lake run out.
        double ground = 0.0;
    };
    /// `shares` are those of the four cells, adding up to 1.
    [[nodiscard]] Shore shore(const std::array<std::uint32_t, 4>& cells, const std::array<double, 4>& shares,
                              double ground) const;

private:
    std::vector<float> levels_;
};

}  // namespace vw::nature
