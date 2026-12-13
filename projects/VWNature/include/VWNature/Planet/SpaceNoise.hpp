#pragma once

#include <VWNature/Land/LandNoise.hpp>
#include <VWShared/Globe/Vector.hpp>

#include <cstdint>

namespace vw::nature {

/// Smooth random values everywhere in space. On the surface of the planet they have no seams
/// and no poles. The same seed gives the same ones on every machine.
class SpaceNoise {
public:
    explicit SpaceNoise(std::uint64_t seed) : seed_(LandNoise::mixed(seed)) {}

    /// From about -1 to 1, with one hill per unit. Layers have nothing in common.
    [[nodiscard]] double wave(const globe::Vector& point, std::uint64_t layer) const;

    /// Adds `count` waves, the first one unit long, each half as long as the one before and
    /// `gain` times as high. Takes the layers from `layer` on.
    [[nodiscard]] double waves(const globe::Vector& point, int count, double gain,
                               std::uint64_t layer) const;

private:
    std::uint64_t seed_;
};

}  // namespace vw::nature
