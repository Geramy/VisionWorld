#pragma once

#include <VWPhysics/Core/Real3.hpp>
#include <VWShared/Globe/Place.hpp>

#include <cmath>
#include <cstdint>

namespace vw::physics {

/// A box with straight sides around a thing, in whole 64ths of a metre from the centre of
/// the planet. So it is as exact on the other side of the planet, or in orbit up to
/// 33,000 km from the centre, as anywhere.
struct Bounds {
    /// 1024 steps of a Place.
    static constexpr int kStepsShift = 10;
    static constexpr float kUnitsPerMetre = 64.0F;

    std::int32_t low[3]{};
    std::int32_t high[3]{};

    /// Around `place`, so far to each side.
    [[nodiscard]] static Bounds around(const globe::Place& place, const Real3& below,
                                       const Real3& above) {
        const auto unit = [](std::int64_t steps) {
            constexpr std::int64_t kFurthest = 0x7FFF'0000;
            const auto units = steps >> kStepsShift;
            return static_cast<std::int32_t>(
                units < -kFurthest ? -kFurthest : (units > kFurthest ? kFurthest : units));
        };
        const auto more = [](float metres) {
            return static_cast<std::int32_t>(metres * kUnitsPerMetre) + 1;
        };
        Bounds bounds;
        bounds.low[0] = unit(place.x) - more(below.x);
        bounds.low[1] = unit(place.y) - more(below.y);
        bounds.low[2] = unit(place.z) - more(below.z);
        bounds.high[0] = unit(place.x) + 1 + more(above.x);
        bounds.high[1] = unit(place.y) + 1 + more(above.y);
        bounds.high[2] = unit(place.z) + 1 + more(above.z);
        return bounds;
    }

    [[nodiscard]] bool operator==(const Bounds&) const = default;

    [[nodiscard]] Bounds joined(const Bounds& other) const {
        Bounds both = *this;
        for (int i = 0; i < 3; ++i) {
            both.low[i] = low[i] < other.low[i] ? low[i] : other.low[i];
            both.high[i] = high[i] > other.high[i] ? high[i] : other.high[i];
        }
        return both;
    }
    [[nodiscard]] Bounds grown(std::int32_t units) const {
        Bounds larger = *this;
        for (int i = 0; i < 3; ++i) {
            larger.low[i] -= units;
            larger.high[i] += units;
        }
        return larger;
    }

    [[nodiscard]] bool meets(const Bounds& other) const {
        return low[0] <= other.high[0] && high[0] >= other.low[0] && low[1] <= other.high[1] &&
               high[1] >= other.low[1] && low[2] <= other.high[2] && high[2] >= other.low[2];
    }
    [[nodiscard]] bool holds(const Bounds& other) const {
        return low[0] <= other.low[0] && high[0] >= other.high[0] && low[1] <= other.low[1] &&
               high[1] >= other.high[1] && low[2] <= other.low[2] && high[2] >= other.high[2];
    }

    /// Half of its surface, the usual measure of how often something will meet it.
    [[nodiscard]] float surface() const {
        const auto x = static_cast<float>(high[0] - low[0]);
        const auto y = static_cast<float>(high[1] - low[1]);
        const auto z = static_cast<float>(high[2] - low[2]);
        return x * y + y * z + z * x;
    }
};

}  // namespace vw::physics
