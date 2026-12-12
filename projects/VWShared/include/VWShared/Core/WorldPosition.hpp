#pragma once

#include <VWSchemas/common/Space_generated.h>

#include <cmath>

namespace vw {

inline constexpr float kSectorSizeMetres = 1024.0F;

[[nodiscard]] inline bool is_finite(const wire::Vec3& v) {
    return std::isfinite(v.x()) && std::isfinite(v.y()) && std::isfinite(v.z());
}

/// True when the position came normalised: finite, and inside its own sector.
[[nodiscard]] inline bool is_valid(const wire::WorldPosition& position) {
    const auto& local = position.local();
    return is_finite(local) && local.x() >= 0.0F && local.x() < kSectorSizeMetres &&
           local.z() >= 0.0F && local.z() < kSectorSizeMetres;
}

}  // namespace vw
