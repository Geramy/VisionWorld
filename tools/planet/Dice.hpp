#pragma once

#include <VWNature/Land/LandNoise.hpp>
#include <VWNature/Planet/SpaceNoise.hpp>
#include <VWShared/Globe/Vector.hpp>

#include <cstdint>

namespace vw::planet_maker {

/// All that is left to chance on a planet. The same seed throws the same numbers.
class Dice : public nature::SpaceNoise {
public:
    explicit Dice(std::uint64_t seed) : SpaceNoise(seed), seed_(nature::LandNoise::mixed(seed)) {}

    /// Three waves() with nothing in common, to move places.
    [[nodiscard]] globe::Vector bend(const globe::Vector& point, int count, double gain,
                                     std::uint64_t layer) const {
        return {waves(point, count, gain, layer), waves(point, count, gain, layer + 10),
                waves(point, count, gain, layer + 20)};
    }

    /// From 0 to 1.
    [[nodiscard]] double part(std::uint64_t throw_number, std::uint64_t layer) const {
        const auto kind = nature::LandNoise::mixed(throw_number * 977 + layer * 0x9E37'79B1U);
        return static_cast<double>(nature::LandNoise::mixed(seed_ ^ kind) >> 11) * 0x1.0p-53;
    }

    /// Any direction is as likely as any other.
    [[nodiscard]] globe::Vector direction(std::uint64_t throw_number, std::uint64_t layer) const {
        for (auto next = throw_number * 64;; next += 3) {
            const globe::Vector way{2.0 * part(next, layer) - 1.0, 2.0 * part(next + 1, layer) - 1.0,
                                    2.0 * part(next + 2, layer) - 1.0};
            const auto squared = way.dot(way);
            if (squared < 1.0 && squared > 0.01) {
                return way.normalized();
            }
        }
    }

private:
    std::uint64_t seed_;
};

}  // namespace vw::planet_maker
