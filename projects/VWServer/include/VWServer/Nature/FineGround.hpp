#pragma once

#include <VWServer/Land/LandNoise.hpp>
#include <VWServer/Nature/Gullies.hpp>
#include <VWServer/Nature/SmoothGround.hpp>

#include <array>
#include <cstdint>

namespace vw::server {

/// What is too small for the cells of an area: humps in the meadows, ribs and gullies in
/// steep rock, dunes in deserts. All places are metres from the start.
class FineGround {
public:
    struct Place {
        double x = 0.0;
        double z = 0.0;
    };

    /// What was found out about the surroundings of a place. Keep one for places that are
    /// asked for in turn, as they are mostly close together.
    struct Memory {
        std::array<LandNoise::Cell, 4> bends;
        std::array<LandNoise::Cell, 2> humps;
        std::array<LandNoise::Cell, 3> ribs;
        std::array<LandNoise::Cell, 2> dunes;
        Gullies::Memory gullies;
    };

    explicit FineGround(std::uint64_t seed) : noise_(seed), gullies_(seed) {}

    /// Bends straight lines of everything larger, such as coasts and rivers.
    [[nodiscard]] Place bent(double x, double z, Memory& memory) const;

    /// The height of the ground with everything small on it. Land stays land, sea stays sea.
    [[nodiscard]] double height(double x, double z, const SmoothGround::Point& ground,
                                double desert, Memory& memory) const;

private:
    [[nodiscard]] double humps(double x, double z, Memory& memory) const;
    [[nodiscard]] double ribs(double x, double z, Memory& memory) const;
    [[nodiscard]] double dunes(double x, double z, Memory& memory) const;

    LandNoise noise_;
    Gullies gullies_;
};

}  // namespace vw::server
