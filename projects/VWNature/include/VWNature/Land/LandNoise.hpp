#pragma once

#include <array>
#include <cstdint>
#include <limits>

namespace vw::nature {

/// Smooth random values, the same ones for the same seed on every machine.
class LandNoise {
public:
    explicit LandNoise(std::uint64_t seed) : seed_(seed) {}

    /// From 0 to 1, with one hill per unit. Layers have nothing in common.
    [[nodiscard]] double at(double x, double z, std::uint64_t layer) const;

    /// From about -1 to 1 and without flat spots along the axes.
    [[nodiscard]] double wave(double x, double z, std::uint64_t layer) const {
        Cell cell;
        return wave(x, z, layer, cell);
    }

    /// What wave() found out about the square around a place. Saves most of the work for
    /// places close together. One for each layer.
    struct Cell {
        struct Way {
            double x = 0.0;
            double z = 0.0;
        };
        double x = std::numeric_limits<double>::quiet_NaN();
        double z = 0.0;
        /// Which way each corner rises.
        std::array<Way, 4> ways{};
    };
    [[nodiscard]] double wave(double x, double z, std::uint64_t layer, Cell& cell) const;

    /// Adds `count` waves, each half as long as the one before and `gain` times as high.
    /// Takes the layers from `layer` on.
    [[nodiscard]] double waves(double x, double z, double longest, int count, double gain,
                               std::uint64_t layer) const;

    /// Random bits for a place.
    [[nodiscard]] std::uint64_t bits(std::int64_t x, std::int64_t z, std::uint64_t layer) const;

    /// Mixes every bit into every other (SplitMix64).
    [[nodiscard]] static std::uint64_t mixed(std::uint64_t value) {
        value += 0x9E37'79B9'7F4A'7C15U;
        value = (value ^ (value >> 30)) * 0xBF58'476D'1CE4'E5B9U;
        value = (value ^ (value >> 27)) * 0x94D0'49BB'1331'11EBU;
        return value ^ (value >> 31);
    }

private:
    [[nodiscard]] double corner(std::int64_t x, std::int64_t z, std::uint64_t layer) const;

    std::uint64_t seed_;
};

}  // namespace vw::nature
