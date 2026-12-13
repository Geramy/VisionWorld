#pragma once

#include <VWClient/Performance/RouteStop.hpp>
#include <VWClientCore/Things/ThingsMoment.hpp>
#include <VWClientCore/World/Scene.hpp>

#include <functional>

namespace vw::client {

/// Land on which as much is built as the server allows: 100 things with nearly 50,000
/// triangles on each square of 32 m.
class RouteTown {
public:
    /// The place that the route is measured from, in the middle of a city.
    [[nodiscard]] static Scene scene();

    /// So many metres to each side of the stop.
    [[nodiscard]] static ThingsMoment around(const RouteStop& stop, float metres);
    /// The same around x and z of any scene. `ground` knows how high it is there.
    [[nodiscard]] static ThingsMoment around(const Scene& scene, const std::function<float(float x, float z)>& ground,
                                             float x, float z, float metres);
};

}  // namespace vw::client
