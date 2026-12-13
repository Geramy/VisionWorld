#pragma once

#include <VWClient/Performance/RouteStop.hpp>
#include <VWClient/Waypoints/WaypointPass.hpp>

#include <vector>

namespace vw::client {

/// As many waypoints as a player may see at once, all of them in the view of a stop.
class RouteSigns {
public:
    RouteSigns(const PipelineFactory& factory, id<MTLDevice> device);

    /// With the uniforms of the scene bound.
    void encode(id<MTLRenderCommandEncoder> encoder, const RouteStop& stop);

private:
    WaypointPass pass_;
    std::vector<ShownWaypoint> signs_;
};

}  // namespace vw::client
