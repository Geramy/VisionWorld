#pragma once

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Land/CityGrid.hpp>

namespace vw::client {

/// Cities around one place, whose middle is that of the one in row and column 0.
inline const land::CityGrid kCities;

/// As good as the same place.
[[nodiscard]] inline bool is_at(const wire::WorldPosition& a, const wire::WorldPosition& b) {
    constexpr auto kTolerance = 0.01F;
    return metres_between(a, b) < kTolerance;
}

}  // namespace vw::client
