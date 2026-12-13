#pragma once

#include <VWPhysics/Core/Real3.hpp>
#include <VWShared/Globe/Place.hpp>

#include <cmath>
#include <cstdint>

namespace vw::physics {

/// So far on from a place, in a straight line.
[[nodiscard]] inline globe::Place moved_on(const globe::Place& place, const Real3& way) {
    const auto steps = [](float metres) {
        return static_cast<std::int64_t>(
            std::floor(static_cast<double>(metres) * globe::Place::kStepsPerMetre + 0.5));
    };
    auto after = place;
    after.x += steps(way.x);
    after.y += steps(way.y);
    after.z += steps(way.z);
    return after;
}

}  // namespace vw::physics
