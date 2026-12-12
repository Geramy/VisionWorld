#include <VWClient/Debug/ViewLog.hpp>

#include <VWClient/Debug/StartupLog.hpp>

#include <array>
#include <cmath>
#include <cstddef>
#include <format>
#include <string>
#include <utility>

namespace vw::client {
namespace {

float degrees(float radians) {
    return radians / HudSpots::kDegree;
}

/// Where the eye's picture has what is `degrees` to the right of straight ahead of it, at the
/// height of its middle, in pixels that are really drawn.
float column_at(cp_drawable_t drawable, std::size_t view, const EyeWindow& eye, float degrees) {
    const auto map = cp_view_get_view_texture_map(cp_drawable_get_view(drawable, view));
    const auto viewport = cp_view_texture_map_get_viewport(map);
    const auto across = (std::tan(degrees * HudSpots::kDegree) + eye.to_left) / (eye.to_left + eye.to_right);
    const auto down = eye.to_top / (eye.to_top + eye.to_bottom);
    const MTLCoordinate2D on_screen{
        static_cast<float>(viewport.originX + viewport.width * static_cast<double>(across)),
        static_cast<float>(viewport.originY + viewport.height * static_cast<double>(down))};
    const auto texture = cp_view_texture_map_get_texture_index(map);
    if (cp_drawable_get_rasterization_rate_map_count(drawable) <= texture) {
        return on_screen.x;
    }
    id<MTLRasterizationRateMap> rates = cp_drawable_get_rasterization_rate_map(drawable, texture);
    return [rates mapScreenToPhysicalCoordinates:on_screen
                                        forLayer:cp_view_texture_map_get_slice_index(map)]
        .x;
}

}  // namespace

void ViewLog::write_once(cp_drawable_t drawable, std::span<const EyeWindow> eyes, const HudFrame& hud) {
    if (std::exchange(is_written_, true)) {
        return;
    }
    for (std::size_t i = 0; i < eyes.size(); ++i) {
        const auto& eye = eyes[i];
        std::string fineness;
        for (const auto at : std::array{-34.0F, -28.0F, -20.0F, 0.0F, 20.0F, 28.0F, 34.0F}) {
            const auto pixels = column_at(drawable, i, eye, at + 0.5F) - column_at(drawable, i, eye, at - 0.5F);
            fineness += std::format(" {:.0f} at {:.0f}", pixels, at);
        }
        StartupLog::write(std::format(
            "Eye {} sees {:.1f} degrees to the left, {:.1f} to the right, {:.1f} up and {:.1f} down; "
            "pixels for a degree:{}",
            i, degrees(std::atan(eye.to_left)), degrees(std::atan(eye.to_right)),
            degrees(std::atan(eye.to_top)), degrees(std::atan(eye.to_bottom)), fineness));
    }
    StartupLog::write(std::format("Map and buttons end at {:.1f} degrees to the sides, {:.1f} up and {:.1f} down",
                                  degrees(hud.side), degrees(hud.top), degrees(-hud.bottom)));
}

}  // namespace vw::client
