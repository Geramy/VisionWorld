#include "RingNet.hpp"

#include "ForEach.hpp"

#include <VWNature/Planet/Turns.hpp>
#include <VWShared/Globe/Ball.hpp>

#include <algorithm>
#include <cmath>

namespace vw::planet_maker {

RingNet::RingNet(std::uint32_t quarter)
    : rings_(quarter),
      metres_(globe::Ball::kRadiusMetres * 1.5707963267948966 / static_cast<double>(quarter)),
      directions_(rings_.cells()),
      beside_(rings_.cells() * kMostNeighbours),
      counts_(rings_.cells()) {
    for_each(rings_.cells(), [&](std::uint32_t cell) { directions_[cell] = rings_.direction_of(cell); });
    for_each(rings_.count(), [&](std::uint32_t ring) { find_neighbours(ring); });
}

std::uint32_t RingNet::cell_at(const globe::Vector& direction) const {
    const auto from_axis = std::sqrt(direction.x * direction.x + direction.z * direction.z);
    const auto down = nature::turns::of(from_axis, direction.y) * 2.0 * rings_.count();
    const auto ring = std::min(rings_.count() - 1, static_cast<std::uint32_t>(down));
    const auto east = nature::turns::of(direction.x, direction.z) * rings_.length(ring);
    return rings_.first(ring) + std::min(rings_.length(ring) - 1, static_cast<std::uint32_t>(east));
}

void RingNet::find_neighbours(std::uint32_t ring) {
    const auto first = rings_.first(ring);
    const auto length = rings_.length(ring);
    for (std::uint32_t i = 0; i < length; ++i) {
        const auto cell = first + i;
        auto* const neighbours = &beside_[cell * kMostNeighbours];
        auto& count = counts_[cell];
        const auto add = [&](std::uint32_t other) {
            const auto* const end = neighbours + count;
            if (other != cell && count < kMostNeighbours && std::find(neighbours, neighbours + count, other) == end) {
                neighbours[count++] = other;
            }
        };
        add(first + (i + 1) % length);
        add(first + (i + length - 1) % length);
        if (ring == 0 || ring == rings_.count() - 1) {
            for (std::uint32_t other = 0; other < length; ++other) {
                add(first + other);
            }
        }
        for (const auto next : {std::int64_t{ring} - 1, std::int64_t{ring} + 1}) {
            if (next < 0 || next >= rings_.count()) {
                continue;
            }
            const auto there = static_cast<std::uint32_t>(next);
            const std::int64_t many = rings_.length(there);
            const auto ratio = static_cast<double>(many) / length;
            const auto middle = (i + 0.5) * ratio - 0.5;
            const auto reach = 0.62 * (1.0 + ratio);
            const auto last = static_cast<std::int64_t>(std::floor(middle + reach));
            for (auto column = static_cast<std::int64_t>(std::ceil(middle - reach)); column <= last; ++column) {
                add(rings_.first(there) + static_cast<std::uint32_t>((column + 2 * many) % many));
            }
        }
    }
}

}  // namespace vw::planet_maker
