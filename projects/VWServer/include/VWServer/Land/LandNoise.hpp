#pragma once

#include <cstdint>

namespace vw::server {

/// Smooth random values, the same ones for the same seed on every machine.
class LandNoise {
public:
    explicit LandNoise(std::uint64_t seed) : seed_(seed) {}

    /// From 0 to 1, with one hill per unit. Layers have nothing in common.
    [[nodiscard]] double at(double x, double z, std::uint64_t layer) const;

private:
    [[nodiscard]] double corner(std::int64_t x, std::int64_t z, std::uint64_t layer) const;

    std::uint64_t seed_;
};

}  // namespace vw::server
