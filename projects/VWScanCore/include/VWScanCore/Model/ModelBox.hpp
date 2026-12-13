#pragma once

#include <VWShared/Avatar/Vector3.hpp>

#include <algorithm>
#include <span>

namespace vw::scan {

/// The room that points take.
struct ModelBox {
    avatar::Vector3 low;
    avatar::Vector3 high;

    /// `points` must not be empty.
    [[nodiscard]] static ModelBox of(std::span<const avatar::Vector3> points) {
        ModelBox box{points.front(), points.front()};
        for (const auto& p : points) {
            box.low = {std::min(box.low.x, p.x), std::min(box.low.y, p.y), std::min(box.low.z, p.z)};
            box.high = {std::max(box.high.x, p.x), std::max(box.high.y, p.y), std::max(box.high.z, p.z)};
        }
        return box;
    }

    [[nodiscard]] avatar::Vector3 size() const { return high - low; }
    [[nodiscard]] float longest_side() const {
        const auto sides = size();
        return std::max({sides.x, sides.y, sides.z});
    }
};

}  // namespace vw::scan
