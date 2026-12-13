#include <VWClientCore/Options/FollowedPlace.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {

bool FollowedPlace::update(const RoomPlacement& room, const HeadPose& head,
                           const wire::WorldPosition& here, const wire::WorldPosition& origin) {
    const auto seen = room.to_room(offset_between(origin, place_));
    const wire::Vec3 way{seen.x() - head.x, seen.y() - head.y, seen.z() - head.z};
    const auto metres = std::max(std::hypot(way.x(), way.y(), way.z()), 0.1F);
    look_ = {{head.x, head.y, head.z}, {way.x() / metres, way.y() / metres, way.z() / metres}};
    const auto walked = offset_between(began_, here);
    return std::hypot(walked.x(), walked.z()) <= kFurthestWalkMetres;
}

}  // namespace vw::client
