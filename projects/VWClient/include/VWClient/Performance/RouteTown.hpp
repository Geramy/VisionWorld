#pragma once

#include <VWClient/Performance/RouteStop.hpp>
#include <VWClientCore/Things/ThingsMoment.hpp>
#include <VWClientCore/World/Scene.hpp>

namespace vw::client {

/// Land on which as much is built as the server allows: 100 things with nearly 50,000
/// triangles on each square of 32 m.
class RouteTown {
public:
    /// The place that the route is measured from, in the middle of a city.
    [[nodiscard]] static Scene scene();

    /// So many metres to each side of the stop.
    [[nodiscard]] static ThingsMoment around(const RouteStop& stop, float metres);
};

}  // namespace vw::client
