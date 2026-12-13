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

/// Metres from one position to the other. Exact enough near a player, whatever
/// their distance from the world's origin.
[[nodiscard]] wire::Vec3 offset_between(const wire::WorldPosition& from,
                                        const wire::WorldPosition& to);

/// The position `offset` metres away, moved into the right sector.
[[nodiscard]] wire::WorldPosition moved_by(const wire::WorldPosition& position,
                                           const wire::Vec3& offset);

/// Metres above height 0.
[[nodiscard]] float height_of(const wire::WorldPosition& position);

/// The place straight above or below, so many metres above height 0.
[[nodiscard]] wire::WorldPosition at_height(const wire::WorldPosition& position, float metres);

[[nodiscard]] float length(const wire::Vec3& v);

}  // namespace vw
