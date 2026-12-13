#pragma once

#include <VWNature/Land/LandNoise.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace vw::nature {

/// The small valleys that rain cuts into steep slopes: they all run downhill, and each
/// splits into smaller ones. Known for any place without its surroundings.
class Gullies {
public:
    explicit Gullies(std::uint64_t seed) : noise_(seed) {}

    static constexpr std::size_t kSizes = 3;

    /// What height() found out about the squares around a place, the largest first. Saves
    /// most of the work for places close together.
    struct Cell {
        struct Middle {
            double x = 0.0;
            double z = 0.0;
        };
        double x = std::numeric_limits<double>::quiet_NaN();
        double z = 0.0;
        std::array<Middle, 9> middles{};
    };
    using Memory = std::array<Cell, kSizes>;

    /// Metres to add to a slope that rises by `rise_x` and `rise_z` for each metre.
    [[nodiscard]] double height(double x, double z, double rise_x, double rise_z,
                                Memory& memory) const;

private:
    struct Stripe {
        /// From -1 in a gully to 1 on a rib.
        double height = 0.0;
        /// How fast that grows across the stripes, for each unit.
        double rise = 0.0;
    };

    /// Stripes one unit wide, at right angles to (`across_x`, `across_z`).
    [[nodiscard]] static Stripe stripe(double x, double z, double across_x, double across_z,
                                       const Cell& cell);
    void look_up(Cell& cell, double x, double z, std::uint64_t layer) const;

    LandNoise noise_;
};

}  // namespace vw::nature
