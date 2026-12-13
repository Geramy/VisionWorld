#include <VWNature/Planet/Rings.hpp>

#include <VWNature/Planet/Turns.hpp>

#include <algorithm>
#include <cmath>

namespace vw::nature {
namespace {

/// How much each of four values in a row counts between the second and the third
/// (Catmull-Rom).
std::array<double, 4> weights_at(double share) {
    const auto t = share;
    return {0.5 * t * (t * (2.0 - t) - 1.0), 0.5 * (t * t * (3.0 * t - 5.0) + 2.0),
            0.5 * t * (t * (4.0 - 3.0 * t) + 1.0), 0.5 * t * t * (t - 1.0)};
}

}  // namespace

Rings::Rings(std::uint32_t quarter) {
    const auto rings = 2 * quarter;
    first_.reserve(rings + 1);
    first_.push_back(0);
    for (std::uint32_t ring = 0; ring < rings; ++ring) {
        const auto from_pole = (static_cast<double>(ring) + 0.5) / (2.0 * static_cast<double>(rings));
        const auto fitting = std::floor(4.0 * static_cast<double>(quarter) * turns::sine(from_pole) + 0.5);
        first_.push_back(first_.back() + static_cast<std::uint32_t>(std::max(3.0, fitting)));
    }
}

std::uint32_t Rings::ring_of(std::uint32_t cell) const {
    return static_cast<std::uint32_t>(std::upper_bound(first_.begin(), first_.end(), cell) -
                                      first_.begin() - 1);
}

globe::Vector Rings::direction_of(std::uint32_t cell) const {
    const auto ring = ring_of(cell);
    const auto from_pole = (static_cast<double>(ring) + 0.5) / (2.0 * static_cast<double>(count()));
    const auto east = (static_cast<double>(cell - first(ring)) + 0.5) / static_cast<double>(length(ring));
    const auto wide = turns::sine(from_pole);
    return {wide * turns::sine(east), turns::cosine(from_pole), wide * turns::cosine(east)};
}

Rings::Blend Rings::around(const globe::Vector& direction) const {
    const auto from_axis = std::sqrt(direction.x * direction.x + direction.z * direction.z);
    const auto down = turns::of(from_axis, direction.y) * 2.0 * static_cast<double>(count()) - 0.5;
    const auto east = turns::of(direction.x, direction.z);
    const auto upper = std::floor(down);

    Blend blend;
    blend.down = weights_at(down - upper);
    for (std::size_t row = 0; row < 4; ++row) {
        auto ring = static_cast<std::int64_t>(upper) + static_cast<std::int64_t>(row) - 1;
        auto there = east;
        // Beyond a pole the rings come back on the other side.
        if (ring < 0 || ring >= count()) {
            ring = ring < 0 ? -1 - ring : 2 * std::int64_t{count()} - 1 - ring;
            there = east < 0.5 ? east + 0.5 : east - 0.5;
        }
        const auto many = length(static_cast<std::uint32_t>(ring));
        const auto along = there * static_cast<double>(many) - 0.5;
        const auto left = std::floor(along);
        blend.along[row] = weights_at(along - left);
        for (std::size_t column = 0; column < 4; ++column) {
            const auto cell = static_cast<std::int64_t>(left) + static_cast<std::int64_t>(column) - 1;
            blend.cells[row][column] =
                first(static_cast<std::uint32_t>(ring)) + static_cast<std::uint32_t>((cell + 2 * std::int64_t{many}) % many);
        }
    }
    return blend;
}

}  // namespace vw::nature
