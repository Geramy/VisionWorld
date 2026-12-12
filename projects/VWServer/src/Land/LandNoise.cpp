#include <VWServer/Land/LandNoise.hpp>

#include <VWServer/Nature/ExactMath.hpp>

#include <array>
#include <cmath>
#include <cstddef>

namespace vw::server {
namespace {

double smooth(double share) {
    return share * share * (3.0 - 2.0 * share);
}

double smoother(double share) {
    return share * share * share * (share * (share * 6.0 - 15.0) + 10.0);
}

using Way = LandNoise::Cell::Way;

constexpr auto kHalf = 0.7071067811865476;
constexpr auto kSteep = 0.9238795325112867;
constexpr auto kFlat = 0.3826834323650898;
constexpr std::array<Way, 16> kWays{{{1, 0},
                                     {kSteep, kFlat},
                                     {kHalf, kHalf},
                                     {kFlat, kSteep},
                                     {0, 1},
                                     {-kFlat, kSteep},
                                     {-kHalf, kHalf},
                                     {-kSteep, kFlat},
                                     {-1, 0},
                                     {-kSteep, -kFlat},
                                     {-kHalf, -kHalf},
                                     {-kFlat, -kSteep},
                                     {0, -1},
                                     {kFlat, -kSteep},
                                     {kHalf, -kHalf},
                                     {kSteep, -kFlat}}};

}  // namespace

double LandNoise::at(double x, double z, std::uint64_t layer) const {
    const auto left = std::floor(x);
    const auto near = std::floor(z);
    const auto column = static_cast<std::int64_t>(left);
    const auto row = static_cast<std::int64_t>(near);
    const auto across = smooth(x - left);
    const auto along = smooth(z - near);
    return exact::mix(
        exact::mix(corner(column, row, layer), corner(column + 1, row, layer), across),
        exact::mix(corner(column, row + 1, layer), corner(column + 1, row + 1, layer), across),
        along);
}

double LandNoise::wave(double x, double z, std::uint64_t layer, Cell& cell) const {
    const auto left = std::floor(x);
    const auto near = std::floor(z);
    if (cell.x != left || cell.z != near) {
        const auto column = static_cast<std::int64_t>(left);
        const auto row = static_cast<std::int64_t>(near);
        const auto key = mixed(seed_ + layer);
        for (std::size_t i = 0; i < 4; ++i) {
            const auto line = mixed(key ^ static_cast<std::uint64_t>(column + static_cast<std::int64_t>(i & 1U)));
            const auto at = static_cast<std::uint64_t>(row + static_cast<std::int64_t>(i >> 1U));
            cell.ways[i] = kWays[mixed(line ^ at) & 15U];
        }
        cell.x = left;
        cell.z = near;
    }
    const auto inside_x = x - left;
    const auto inside_z = z - near;
    const auto slope = [&](std::size_t corner, double dx, double dz) {
        const auto& way = cell.ways[corner];
        return way.x * dx + way.z * dz;
    };
    const auto across = smoother(inside_x);
    const auto near_side =
        exact::mix(slope(0, inside_x, inside_z), slope(1, inside_x - 1.0, inside_z), across);
    const auto far_side = exact::mix(slope(2, inside_x, inside_z - 1.0),
                                     slope(3, inside_x - 1.0, inside_z - 1.0), across);
    return 1.5 * exact::mix(near_side, far_side, smoother(inside_z));
}

double LandNoise::waves(double x, double z, double longest, int count, double gain,
                        std::uint64_t layer) const {
    auto sum = 0.0;
    auto height = 1.0;
    auto frequency = 1.0 / longest;
    for (auto i = 0; i < count; ++i) {
        // Moved, or all waves would be zero at the start.
        sum += height * wave(x * frequency + 0.37 * (i + 1), z * frequency + 0.71 * (i + 1),
                             layer + static_cast<std::uint64_t>(i));
        height *= gain;
        frequency *= 2.03;
    }
    return sum;
}

std::uint64_t LandNoise::bits(std::int64_t x, std::int64_t z, std::uint64_t layer) const {
    const auto column = mixed(seed_ + layer) ^ static_cast<std::uint64_t>(x);
    return mixed(mixed(column) ^ static_cast<std::uint64_t>(z));
}

double LandNoise::corner(std::int64_t x, std::int64_t z, std::uint64_t layer) const {
    return static_cast<double>(bits(x, z, layer) >> 11) * 0x1.0p-53;
}

}  // namespace vw::server
