#include <VWClient/Performance/RouteView.hpp>

#include <VWClient/Performance/HeadsetEyes.hpp>
#include <VWClient/Performance/RouteLand.hpp>

#include <cmath>
#include <iterator>
#include <numbers>

namespace vw::client {
namespace {

constexpr float kEyeHeight = VW_FIGURE_EYE_HEIGHT;

}  // namespace

simd_float4x4 RouteView::turned(const RouteStop& stop) {
    constexpr auto kRadians = std::numbers::pi_v<float> / 180.0F;
    return simd_matrix4x4(simd_mul(simd_quaternion(stop.yaw * kRadians, simd_float3{0, 1, 0}),
                                   simd_quaternion(stop.pitch * kRadians, simd_float3{1, 0, 0})));
}

simd_float4x4 RouteView::projection(EyeTargets::Size size, std::size_t eye) {
    if (size.is_as_headset) {
        return HeadsetEyes::clip_from_eye(eye);
    }
    constexpr float kNear = 0.1F;
    const auto across = 1.0F / std::tan(50.0F * std::numbers::pi_v<float> / 180.0F);
    const auto shape = static_cast<float>(size.width) / static_cast<float>(size.height);
    return {{{across, 0, 0, 0}, {0, across * shape, 0, 0}, {0, 0, 0, -1}, {0, 0, kNear, 0}}};
}

float RouteView::lift(const RouteStop& stop) {
    return stop.land == RouteStop::Land::BuiltIn ? 0.0F : RouteLand::kLiftMetres;
}

float RouteView::ground_height(const RouteStop& stop) {
    return PreviewTerrain::surface_at(stop.x, stop.z).position.y + lift(stop);
}

simd_float4x4 RouteView::world_from_head(const RouteStop& stop) {
    auto world_from_head = turned(stop);
    world_from_head.columns[3] = {stop.x, ground_height(stop) + kEyeHeight, stop.z, 1};
    return world_from_head;
}

simd_float4x4 RouteView::head_from_eye(std::size_t eye) {
    constexpr float kHalfEyeGap = 0.032F;
    auto head_from_eye = matrix_identity_float4x4;
    head_from_eye.columns[3].x = eye == 0 ? -kHalfEyeGap : kHalfEyeGap;
    return head_from_eye;
}

VWSceneUniforms RouteView::uniforms(const RouteStop& stop, FrameParts parts, EyeTargets::Size size) {
    VWSceneUniforms uniforms{};
    uniforms.sun_direction = simd_normalize(simd_float3{0.45F, 0.55F, -0.35F});
    uniforms.sea_level = PreviewTerrain::kSeaLevel + lift(stop);
    uniforms.time_seconds = 3.0F;
    uniforms.ground_offset = {512.0F, 512.0F};
    uniforms.clouds = {.pattern = {{12000.0F, 31000.0F}, {2000.0F, 5000.0F}},
                       .change = 11.3F,
                       .cover = parts.has(FramePart::Clouds) ? 0.45F : 0.0F,
                       .seed = 7};

    for (std::size_t i = 0; i < std::size(uniforms.views); ++i) {
        const auto world_from_eye = simd_mul(world_from_head(stop), head_from_eye(i));
        auto& view = uniforms.views[i];
        view.projection_from_world = simd_mul(projection(size, i), simd_inverse(world_from_eye));
        view.world_from_clip = simd_inverse(view.projection_from_world);
        view.eye_position = world_from_eye.columns[3].xyz;
        uniforms.middle_eye += view.eye_position / static_cast<float>(std::size(uniforms.views));
    }
    return uniforms;
}

}  // namespace vw::client
