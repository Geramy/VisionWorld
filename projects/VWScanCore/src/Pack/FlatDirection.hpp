#pragma once

#include <VWShared/Avatar/Vector3.hpp>

#include <array>
#include <cmath>
#include <cstdint>

namespace vw::scan {

/// A direction as the point where it meets an octahedron, laid flat, as in
/// tools/avatar/packing/person_file.py and People.metal.
struct FlatDirection {
    [[nodiscard]] static std::array<std::int16_t, 2> of(const avatar::Vector3& v) {
        const float sum = std::abs(v.x) + std::abs(v.y) + std::abs(v.z);
        if (!(sum > 0)) {
            return {0, 0};
        }
        float x = v.x / sum;
        float y = v.y / sum;
        if (v.z < 0) {
            const float turned = (1 - std::abs(y)) * (x >= 0 ? 1.0F : -1.0F);
            y = (1 - std::abs(x)) * (y >= 0 ? 1.0F : -1.0F);
            x = turned;
        }
        const auto whole = [](float share) { return static_cast<std::int16_t>(std::lround(share * 32767)); };
        return {whole(x), whole(y)};
    }
};

}  // namespace vw::scan
