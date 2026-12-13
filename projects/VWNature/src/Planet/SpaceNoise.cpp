#include <VWNature/Planet/SpaceNoise.hpp>

#include <VWNature/Shape/ExactMath.hpp>

#include <cmath>

namespace vw::nature {
namespace {

double smoother(double share) {
    return share * share * share * (share * (share * 6.0 - 15.0) + 10.0);
}

std::uint64_t whole(double floored) {
    return static_cast<std::uint64_t>(static_cast<std::int64_t>(floored));
}

/// Which way the ground of a corner rises, from 30 random bits.
globe::Vector way(std::uint64_t bits) {
    const auto part = [](std::uint64_t ten) { return static_cast<double>(ten & 1023U) - 511.5; };
    return {part(bits), part(bits >> 10), part(bits >> 20)};
}

/// Brings the highest waves to about 1.
constexpr auto kHeight = 1.0 / 420.0;

}  // namespace

double SpaceNoise::wave(const globe::Vector& point, std::uint64_t layer) const {
    const globe::Vector corner{std::floor(point.x), std::floor(point.y), std::floor(point.z)};
    const auto inside = point - corner;
    const auto key = seed_ + layer * 0xD6E8'FEB8'6659'FD93U;
    const auto slope = [&](std::uint64_t right, std::uint64_t up, std::uint64_t far) {
        const auto bits = LandNoise::mixed(key ^ (whole(corner.x) + right) * 0x8DA6'B343U ^
                                           (whole(corner.y) + up) * 0xD816'3841U << 13U ^
                                           (whole(corner.z) + far) * 0xCB1A'B31FU << 27U);
        return way(bits).dot({inside.x - static_cast<double>(right),
                              inside.y - static_cast<double>(up),
                              inside.z - static_cast<double>(far)}) * kHeight;
    };
    const auto x = smoother(inside.x);
    const auto y = smoother(inside.y);
    const auto sheet = [&](std::uint64_t far) {
        return exact::mix(exact::mix(slope(0, 0, far), slope(1, 0, far), x),
                          exact::mix(slope(0, 1, far), slope(1, 1, far), x), y);
    };
    return exact::mix(sheet(0), sheet(1), smoother(inside.z));
}

double SpaceNoise::waves(const globe::Vector& point, int count, double gain,
                         std::uint64_t layer) const {
    auto sum = 0.0;
    auto height = 1.0;
    auto place = point;
    for (auto i = 0; i < count; ++i) {
        sum += height * wave(place, layer + static_cast<std::uint64_t>(i));
        height *= gain;
        place = place * 2.03;
    }
    return sum;
}

}  // namespace vw::nature
