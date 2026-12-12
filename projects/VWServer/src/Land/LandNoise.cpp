#include <VWServer/Land/LandNoise.hpp>

#include <cmath>

namespace vw::server {
namespace {

/// Mixes every bit into every other (SplitMix64).
std::uint64_t mixed(std::uint64_t value) {
    value += 0x9E37'79B9'7F4A'7C15U;
    value = (value ^ (value >> 30)) * 0xBF58'476D'1CE4'E5B9U;
    value = (value ^ (value >> 27)) * 0x94D0'49BB'1331'11EBU;
    return value ^ (value >> 31);
}

double smooth(double share) {
    return share * share * (3.0 - 2.0 * share);
}

}  // namespace

double LandNoise::at(double x, double z, std::uint64_t layer) const {
    const auto left = std::floor(x);
    const auto near = std::floor(z);
    const auto column = static_cast<std::int64_t>(left);
    const auto row = static_cast<std::int64_t>(near);
    const auto across = smooth(x - left);
    const auto along = smooth(z - near);
    return std::lerp(
        std::lerp(corner(column, row, layer), corner(column + 1, row, layer), across),
        std::lerp(corner(column, row + 1, layer), corner(column + 1, row + 1, layer), across),
        along);
}

double LandNoise::corner(std::int64_t x, std::int64_t z, std::uint64_t layer) const {
    const auto column = mixed(seed_ + layer) ^ static_cast<std::uint64_t>(x);
    const auto bits = mixed(mixed(column) ^ static_cast<std::uint64_t>(z));
    return static_cast<double>(bits >> 11) * 0x1.0p-53;
}

}  // namespace vw::server
