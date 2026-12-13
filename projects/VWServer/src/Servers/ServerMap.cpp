#include <VWServer/Servers/ServerMap.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>

namespace vw::server {

std::uint16_t ServerMap::server_of(const wire::WorldPosition& place) const {
    const auto found = std::ranges::find_if(areas_, [&](const ServerArea& area) {
        const auto way = offset_between(area.middle, place);
        return length({way.x(), 0.0F, way.z()}) < area.radius_metres;
    });
    return found == areas_.end() ? kMain : found->server;
}

}  // namespace vw::server
