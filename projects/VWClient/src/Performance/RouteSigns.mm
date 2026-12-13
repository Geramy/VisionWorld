#include <VWClient/Performance/RouteSigns.hpp>

#include <VWClient/Performance/RouteView.hpp>
#include <VWClientCore/Waypoints/WaypointChoice.hpp>

#include <memory>

namespace vw::client {
namespace {

/// With the name of a city and a friend.
std::shared_ptr<const SignPicture> make_picture() {
    constexpr auto kPixels = static_cast<std::size_t>(ShownWaypoint::kPixelsPerPoint);
    auto picture = std::make_shared<SignPicture>();
    picture->width = 240 * kPixels;
    picture->height = static_cast<std::size_t>(ShownWaypoint::kLinePoints) * kPixels;
    picture->pixels.assign(picture->width * picture->height * 4, 200);
    return picture;
}

}  // namespace

RouteSigns::RouteSigns(const PipelineFactory& factory, id<MTLDevice> device) : pass_(factory, device) {
    constexpr int kColumns = 4;
    constexpr float kApart = 14 * HudSpots::kDegree;
    for (int i = 0; i < static_cast<int>(WaypointChoice::kMostSigns); ++i) {
        const auto yaw = (static_cast<float>(i % kColumns) - 1.5F) * kApart;
        const auto row = static_cast<float>(i / kColumns);
        signs_.push_back({.picture = make_picture(),
                          .stand = WaypointStand::of({std::sin(yaw) * 900, row * 90, -std::cos(yaw) * 900}),
                          .at_edge = std::nullopt,
                          .is_goal = i == 0,
                          .is_behind_land = i % 2 == 1});
    }
}

void RouteSigns::encode(id<MTLRenderCommandEncoder> encoder, const RouteStop& stop) {
    pass_.encode(encoder, signs_, RouteView::world_from_head(stop));
}

}  // namespace vw::client
