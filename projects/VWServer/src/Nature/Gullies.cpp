#include <VWServer/Nature/Gullies.hpp>

#include <VWServer/Nature/ExactMath.hpp>

#include <cmath>

namespace vw::server {
namespace {

constexpr auto kTurn = 6.283185307179586;

/// A sine from parabolas, for a share of a whole turn.
double sine(double turns) {
    const auto share = turns - std::floor(turns);
    return share < 0.5 ? 16.0 * share * (0.5 - share) : -16.0 * (share - 0.5) * (1.0 - share);
}

double share_of(std::uint64_t bits) {
    return static_cast<double>(bits & 0xFFFF) / 65'536.0;
}

}  // namespace

double Gullies::height(double x, double z, double rise_x, double rise_z,
                       Memory& memory) const {
    auto width = 118.0;
    auto sum = 0.0;
    for (std::size_t size = 0; size < kSizes; ++size) {
        const auto steep = exact::length(rise_x, rise_z);
        if (steep < 1e-6) {
            break;
        }
        const auto across_x = -rise_z / steep;
        const auto across_z = rise_x / steep;
        look_up(memory[size], x / width, z / width, 640 + size);
        const auto [height, rise] = stripe(x / width, z / width, across_x, across_z, memory[size]);
        const auto deep = 0.085 * width * std::min(steep, 1.0);
        sum += deep * height;
        // The sides of a gully send the smaller ones into it.
        rise_x += 1.6 * across_x * deep * rise / width;
        rise_z += 1.6 * across_z * deep * rise / width;
        width *= 0.43;
    }
    return sum;
}

void Gullies::look_up(Cell& cell, double x, double z, std::uint64_t layer) const {
    const auto left = std::floor(x);
    const auto near = std::floor(z);
    if (cell.x == left && cell.z == near) {
        return;
    }
    cell.x = left;
    cell.z = near;
    for (std::size_t i = 0; i < cell.middles.size(); ++i) {
        const auto column = left + static_cast<double>(i % 3) - 1.0;
        const auto row = near + static_cast<double>(i / 3) - 1.0;
        const auto bits = noise_.bits(static_cast<std::int64_t>(column),
                                      static_cast<std::int64_t>(row), layer);
        cell.middles[i] = {column + share_of(bits), row + share_of(bits >> 16)};
    }
}

/// Every cell around has stripes of its own, and the place lies in all of them a little.
Gullies::Stripe Gullies::stripe(double x, double z, double across_x, double across_z,
                                const Cell& cell) {
    Stripe stripe;
    auto total = 0.0;
    for (const auto& middle : cell.middles) {
        const auto from_x = x - middle.x;
        const auto from_z = z - middle.z;
        const auto near_share = 1.0 - (from_x * from_x + from_z * from_z);
        if (near_share <= 0.0) {
            continue;
        }
        const auto weight = near_share * near_share;
        const auto turns = from_x * across_x + from_z * across_z;
        stripe.height += weight * sine(turns + 0.25);
        stripe.rise -= weight * kTurn * sine(turns);
        total += weight;
    }
    // Never 0 / 0, as a place far from every middle has no stripes at all.
    constexpr auto kLittle = 0.02;
    return {stripe.height / (total + kLittle), stripe.rise / (total + kLittle)};
}

}  // namespace vw::server
