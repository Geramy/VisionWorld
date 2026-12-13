#pragma once

#include <VWSchemas/common/Space_generated.h>
#include <VWShared/Globe/Place.hpp>

#include <cmath>

namespace vw::wire {

[[nodiscard]] inline bool operator==(const WorldPosition& a, const WorldPosition& b) {
    return a.x() == b.x() && a.y() == b.y() && a.z() == b.z();
}

}  // namespace vw::wire

namespace vw {

[[nodiscard]] inline bool is_finite(const wire::Vec3& v) {
    return std::isfinite(v.x()) && std::isfinite(v.y()) && std::isfinite(v.z());
}

[[nodiscard]] inline globe::Place place_of(const wire::WorldPosition& position) {
    return {position.x(), position.y(), position.z()};
}
[[nodiscard]] inline wire::WorldPosition position_of(const globe::Place& place) {
    return {place.x, place.y, place.z};
}

/// False for what no honest program sends; see globe::Place::is_valid().
[[nodiscard]] inline bool is_valid(const wire::WorldPosition& position) {
    return place_of(position).is_valid();
}

/// The way over the ground from one position to the other, for whoever looks north at the
/// first: so many metres to the east, up and to the south. The ground is measured at the
/// level of the sea, along the shortest way. Exact near a player, wherever that is.
[[nodiscard]] wire::Vec3 offset_between(const wire::WorldPosition& from, const wire::WorldPosition& to);

/// The position that far away: moved_by(a, offset_between(a, b)) is b.
[[nodiscard]] wire::WorldPosition moved_by(const wire::WorldPosition& position, const wire::Vec3& offset);

/// In a straight line. Costs much less than offset_between.
[[nodiscard]] float metres_between(const wire::WorldPosition& a, const wire::WorldPosition& b);

/// Metres above height 0, the level of the sea.
[[nodiscard]] float height_of(const wire::WorldPosition& position);

/// The place straight above or below, so many metres above height 0.
[[nodiscard]] wire::WorldPosition at_height(const wire::WorldPosition& position, float metres);

[[nodiscard]] float length(const wire::Vec3& v);

}  // namespace vw
