#include <VWClientCore/Map/MapMarks.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

/// Whatever is too far away stands at the rim.
MapMark mark_at(MapPoint place, float size, float distant_size, MapMark::Kind kind) {
    const auto distance = std::hypot(place.right, place.up);
    if (distance <= MapMarks::kRim) {
        return {place, size, kind};
    }
    const auto share = MapMarks::kRim / distance;
    // It shrinks on the way out, so nobody seems to stand still at once.
    const auto beyond = std::min((distance - MapMarks::kRim) * 4.0F, 1.0F);
    return {{place.right * share, place.up * share}, std::lerp(size, distant_size, beyond), kind};
}

}  // namespace

std::span<const MapMark> MapMarks::place(const MapLens& lens, const MapLens::Place& self,
                                         std::span<const AvatarPose> people,
                                         const std::optional<MapLens::Place>& marked) {
    const auto size = settings_.size;
    marks_.clear();
    for (const auto& person : people.first(std::min(people.size(), kMaxPeople))) {
        marks_.push_back(mark_at(lens.to_map({person.offset.x(), person.offset.z()}),
                                 kPersonSize * size, kDistantSize * size, MapMark::Kind::Person));
    }
    marks_.push_back({lens.north(), kNorthSize * size, MapMark::Kind::North});
    if (settings_.closing_mark) {
        marks_.push_back(*settings_.closing_mark);
    }
    if (marked) {
        marks_.push_back(mark_at(lens.to_map(*marked), kMarkedSize * size, kMarkedSize * size,
                                 MapMark::Kind::Marked));
    }
    marks_.push_back(
        mark_at(lens.to_map(self), kSelfSize * size, kSelfSize * size, MapMark::Kind::Self));
    return marks_;
}

}  // namespace vw::client
