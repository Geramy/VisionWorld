#include "AreaBorder.hpp"

#include <VWShared/Globe/Ball.hpp>

#include <algorithm>
#include <cmath>

namespace vw::nature {

float AreaBorder::measure(const globe::Vector& direction) const {
    constexpr auto kFar = 2'000.0F;
    const auto planned = surface_.bent(direction, 1.0);
    const auto around = rings_.around(planned);
    struct Nearest {
        double squared = 9.0;
        globe::Vector middle;
    };
    Nearest own;
    Nearest other;
    for (const auto& ring : around.cells) {
        for (const auto cell : ring) {
            const auto middle = rings_.direction_of(cell);
            const auto apart = planned - middle;
            auto& nearest = channels_.area(cell) == area_ ? own : other;
            if (apart.dot(apart) < nearest.squared) {
                nearest = {apart.dot(apart), middle};
            }
        }
    }
    if (own.squared > 1.0) {
        return -kFar;
    }
    if (other.squared > 1.0) {
        return kFar;
    }
    // To the line in the middle between the two.
    const auto apart = std::max(1.0e-9, (other.middle - own.middle).length());
    const auto metres = (other.squared - own.squared) / (2.0 * apart) * globe::Ball::kRadiusMetres;
    return std::clamp(static_cast<float>(metres), -kFar, kFar);
}

void AreaBorder::unstretch() {
    const auto planned = inside_;
    const auto side = planned.side();
    for (std::size_t z = 0; z < side; ++z) {
        for (std::size_t x = 0; x < side; ++x) {
            const auto cell = planned.index(x, z);
            auto steepest = stride_metres_;
            for (const auto other : {x > 0 ? cell - 1 : cell, x + 1 < side ? cell + 1 : cell,
                                     z > 0 ? cell - side : cell, z + 1 < side ? cell + side : cell}) {
                steepest = std::max(steepest, std::abs(planned[other] - planned[cell]));
            }
            // Along both axes it could be as steep.
            inside_[cell] = planned[cell] * stride_metres_ / std::min(steepest * 1.4F, 8.0F * stride_metres_);
        }
    }
}

float AreaBorder::at(std::size_t x, std::size_t z) const {
    const auto column = std::min(x / kStride, inside_.side() - 2);
    const auto row = std::min(z / kStride, inside_.side() - 2);
    const auto across = static_cast<float>(x - column * kStride) / static_cast<float>(kStride);
    const auto along = static_cast<float>(z - row * kStride) / static_cast<float>(kStride);
    const auto cell = inside_.index(column, row);
    const auto mix = [](float a, float b, float share) { return a + (b - a) * share; };
    return mix(mix(inside_[cell], inside_[cell + 1], across),
               mix(inside_[cell + inside_.side()], inside_[cell + inside_.side() + 1], across), along);
}

}  // namespace vw::nature
