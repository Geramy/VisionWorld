#include <VWClient/Hud/EyeWindows.hpp>

namespace vw::client {
namespace {

wire::Vec3 vector(const simd_float4& v) {
    return {v.x, v.y, v.z};
}

}  // namespace

std::vector<EyeWindow> eye_windows(cp_drawable_t drawable) {
    std::vector<EyeWindow> eyes;
    for (std::size_t i = 0; i < cp_drawable_get_view_count(drawable); ++i) {
        const auto from_eye = cp_view_get_transform(cp_drawable_get_view(drawable, i));
        const auto projection =
            cp_drawable_compute_projection(drawable, cp_axis_direction_convention_right_up_back, i);
        const auto wide = projection.columns[0].x;
        const auto high = projection.columns[1].y;
        const auto aside = projection.columns[2].x;
        const auto above = projection.columns[2].y;
        eyes.push_back({.place = vector(from_eye.columns[3]),
                        .right = vector(from_eye.columns[0]),
                        .up = vector(from_eye.columns[1]),
                        .back = vector(from_eye.columns[2]),
                        .to_left = (1 - aside) / wide,
                        .to_right = (1 + aside) / wide,
                        .to_top = (1 + above) / high,
                        .to_bottom = (1 - above) / high});
    }
    return eyes;
}

}  // namespace vw::client
