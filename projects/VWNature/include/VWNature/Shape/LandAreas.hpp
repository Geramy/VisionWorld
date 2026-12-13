#pragma once

#include <VWNature/Land/LandNoise.hpp>

#include <compare>
#include <cstdint>

namespace vw::nature {

/// Counts areas from the one with the start.
struct LandAreaId {
    [[nodiscard]] auto operator<=>(const LandAreaId&) const = default;

    std::int64_t x = 0;
    std::int64_t z = 0;
};

/// Parts the world into uneven areas with sea at all their borders. Each has its own
/// rivers, so each can be worked out alone. All places are metres from the start.
class LandAreas {
public:
    enum class Kind : std::uint8_t { Continent, Giant, Islands, OpenSea };

    struct Area {
        LandAreaId id;
        Kind kind = Kind::OpenSea;
        double x = 0.0;
        double z = 0.0;
        /// No land is further from the middle.
        double radius = 0.0;
    };

    struct Spot {
        Area area;
        /// How far the next area is.
        double to_border = 0.0;
        /// Both are measured on bent ground, so that no border is straight.
        double to_middle = 0.0;
    };

    /// The most that bending moves a place.
    static constexpr double kBend = 3'200.0;

    explicit LandAreas(std::uint64_t seed) : noise_(seed) {}

    [[nodiscard]] Spot at(double x, double z) const;
    [[nodiscard]] Area area(const LandAreaId& id) const;

private:
    LandNoise noise_;
};

}  // namespace vw::nature
