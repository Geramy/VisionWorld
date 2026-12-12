#pragma once

#include <VWServer/Land/LandNoise.hpp>
#include <VWServer/Nature/LandAreas.hpp>

#include <cstdint>

namespace vw::server {

/// What every place of the world is meant to become, before water wears it: where the
/// sea is, where mountains rise and how much rain falls. Known for any place at once.
/// All places are metres from the start, all heights metres above the sea.
class LandPlan {
public:
    static constexpr double kDeepest = -70.0;
    /// So close to the border of an area the sea is at its deepest everywhere.
    static constexpr double kOnlySea = 400.0;

    explicit LandPlan(std::uint64_t seed);

    /// Land above 0, and about 1 far from any coast.
    [[nodiscard]] double lie(double x, double z) const;
    [[nodiscard]] static double sea_bed(double lie);

    /// How fast the ground rises, in metres for each unit of WaterWear's time.
    [[nodiscard]] double rise(double x, double z, double lie) const;
    /// How easily water takes the ground away, about 1.
    [[nodiscard]] double softness(double x, double z) const;
    /// How much water falls, about 1.
    [[nodiscard]] double rain(double x, double z) const;

    /// At the height of the sea, from 0 for ice to 1 for the hottest.
    [[nodiscard]] double warmth(double x, double z) const;
    /// From 0 for a desert to 1.
    [[nodiscard]] double moisture(double x, double z) const;

    [[nodiscard]] const LandAreas& areas() const { return areas_; }
    [[nodiscard]] const LandNoise& noise() const { return noise_; }

private:
    [[nodiscard]] double plain_lie(double x, double z, const LandAreas::Spot& spot) const;
    /// 0 on the line that a range of mountains follows.
    [[nodiscard]] double range_line(double x, double z) const;

    LandNoise noise_;
    LandAreas areas_;
    /// What to take away so that a coast and a range are in sight of the start.
    double lie_at_coast_;
    double line_at_range_;
};

}  // namespace vw::server
