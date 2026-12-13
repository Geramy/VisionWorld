#include <VWClientCore/Waypoints/WaypointWords.hpp>

#include <cmath>

namespace vw::client {

WaypointWords::Place WaypointWords::place(const Waypoint& waypoint, float metres) {
    return {.kind = waypoint.id.kind,
            .name = waypoint.name,
            .city = waypoint.city,
            .metres = rounded(metres)};
}

float WaypointWords::rounded(float metres) {
    const auto step = metres < 300.0F     ? 10.0F
                      : metres < 1'500.0F ? 50.0F
                      : metres < 16'000.0F ? 100.0F
                                           : 1'000.0F;
    return std::round(metres / step) * step;
}

}  // namespace vw::client
