#include <VWClientCore/Map/MapMarks.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

MapMark mark_of(const MapLens& lens, const AvatarPose& person) {
    const auto place = lens.to_map({person.offset.x(), person.offset.z()});
    const auto distance = std::hypot(place.right, place.up);
    if (distance <= MapMarks::kRim) {
        return {place, MapMarks::kPersonSize, MapMark::Kind::Person};
    }
    const auto share = MapMarks::kRim / distance;
    // It shrinks on the way out, so nobody seems to stand still at once.
    const auto beyond = std::min((distance - MapMarks::kRim) * 4.0F, 1.0F);
    return {{place.right * share, place.up * share},
            std::lerp(MapMarks::kPersonSize, MapMarks::kDistantSize, beyond),
            MapMark::Kind::Person};
}

}  // namespace

std::span<const MapMark> MapMarks::place(const MapLens& lens, std::span<const AvatarPose> people) {
    marks_.clear();
    for (const auto& person : people.first(std::min(people.size(), kMaxPeople))) {
        marks_.push_back(mark_of(lens, person));
    }
    marks_.push_back({lens.north(), kNorthSize, MapMark::Kind::North});
    marks_.push_back({{}, kSelfSize, MapMark::Kind::Self});
    return marks_;
}

}  // namespace vw::client
