#include <VWClient/Waypoints/WaypointPass.hpp>

#include <VWClient/Sign/PictureUpload.hpp>
#include <VWClient/Waypoints/WaypointShaderTypes.h>
#include <VWClientCore/Hud/HudSpots.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

namespace vw::client {
namespace {

constexpr auto kHalfLine = WaypointStand::kHalfLine;
constexpr auto kGoal = WaypointStand::kGoal;
constexpr float kLineWidth = 0.06F * HudSpots::kDegree;
/// A little paler where land hides the place, but still with enough contrast.
constexpr float kBehindLand = 0.85F;

simd_float3 simd(const wire::Vec3& v) { return {v.x(), v.y(), v.z()}; }

/// What belongs to one sign, from the eyes.
struct Frame {
    simd_float3 right;
    simd_float3 up;
    float metres_per_point;
};

Frame frame_for(simd_float3 way, float scale) {
    const auto ahead = simd_normalize(way);
    const auto right = simd_normalize(simd_cross(ahead, simd_float3{0, 1, 0}));
    return {.right = right,
            .up = simd_cross(right, ahead),
            .metres_per_point = std::tan(kHalfLine) * scale * simd_length(way) * 2.0F / ShownWaypoint::kLinePoints};
}

simd_float3 way_to_sign(const ShownWaypoint& sign, const simd_float4x4& world_from_head) {
    if (!sign.at_edge) {
        return simd(sign.stand.sign);
    }
    const auto& [yaw, pitch, turn] = *sign.at_edge;
    const simd_float4 in_view{-std::sin(yaw) * std::cos(pitch), std::sin(pitch),
                              -std::cos(yaw) * std::cos(pitch), 0.0F};
    return simd_mul(world_from_head, in_view).xyz * sign.stand.metres;
}

VWWaypoint shape_of(const ShownWaypoint& sign, simd_float3 eye, simd_float3 way, const Frame& frame) {
    constexpr float kRim = 0.03F;
    constexpr float kRimOfGoal = 0.10F;
    const auto corner = ShownWaypoint::kLinePoints / 2.0F;
    const auto scale = frame.metres_per_point / (ShownWaypoint::kPixelsPerPoint * 2.0F);
    const auto half_width = static_cast<float>(sign.picture->width) * scale;
    const auto half_height = static_cast<float>(sign.picture->height) * scale;
    // One with more places grows upwards.
    const auto raised = half_height - corner * frame.metres_per_point;
    return {.centre = eye + way + frame.up * raised,
            .right = frame.right * half_width,
            .up = frame.up * half_height,
            .half_size = simd_float2{half_width, half_height} / (corner * frame.metres_per_point),
            .rim = sign.is_goal ? kRimOfGoal : kRim,
            .opacity = sign.opacity * (sign.is_behind_land ? kBehindLand : 1.0F),
            .is_dashed = 0};
}

std::optional<VWWaypoint> line_of(const ShownWaypoint& sign, simd_float3 eye, const Frame& frame) {
    const auto half_line = std::tan(kHalfLine) * (sign.is_goal ? kGoal : 1.0F) * sign.stand.metres;
    const auto top = simd(sign.stand.sign) - frame.up * half_line;
    const auto foot = simd(sign.stand.foot);
    if (sign.at_edge || top.y <= foot.y) {
        return std::nullopt;
    }
    /// Room for the dot at its lower end.
    constexpr float kWidths = 4.0F;
    const auto width = kLineWidth * sign.stand.metres * (sign.is_goal ? 1.5F : 1.0F);
    const auto half = (top - foot) / 2;
    return VWWaypoint{.centre = eye + foot + half,
                      .right = frame.right * width * kWidths,
                      .up = half,
                      .half_size = {kWidths, simd_length(half) / width},
                      .rim = 0.0F,
                      .opacity = sign.opacity * (sign.is_behind_land ? kBehindLand : 1.0F),
                      .is_dashed = sign.is_behind_land ? 1 : 0};
}

}  // namespace

WaypointPass::WaypointPass(const PipelineFactory& factory, id<MTLDevice> device)
    : device_(device),
      lines_(factory.make_pipeline(@"waypoint_vertex", @"waypoint_line_fragment", Blending::Transparent)),
      signs_(factory.make_pipeline(@"waypoint_vertex", @"waypoint_sign_fragment", Blending::Transparent)),
      depth_(factory.make_depth_state(DepthUse::CoverAll)) {}

void WaypointPass::encode(id<MTLRenderCommandEncoder> encoder, std::span<const ShownWaypoint> signs,
                          const simd_float4x4& world_from_head) {
    if (signs.empty()) {
        loaded_.clear();
        return;
    }
    const auto eye = world_from_head.columns[3].xyz;
    std::vector<VWWaypoint> lines;
    std::vector<VWWaypoint> shapes;
    for (const auto& sign : signs) {
        const auto way = way_to_sign(sign, world_from_head);
        const auto frame = frame_for(way, sign.is_goal ? kGoal : 1.0F);
        shapes.push_back(shape_of(sign, eye, way, frame));
        if (const auto line = line_of(sign, eye, frame)) {
            lines.push_back(*line);
        }
    }
    [encoder setDepthStencilState:depth_];
    if (!lines.empty()) {
        [encoder setRenderPipelineState:lines_];
        [encoder setVertexBytes:lines.data() length:lines.size() * sizeof(VWWaypoint) atIndex:VWBufferIndexSign];
        [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip
                    vertexStart:0
                    vertexCount:4
                  instanceCount:lines.size()];
    }
    [encoder setRenderPipelineState:signs_];
    [encoder setVertexBytes:shapes.data() length:shapes.size() * sizeof(VWWaypoint) atIndex:VWBufferIndexSign];
    std::vector<Loaded> loaded;
    for (std::size_t i = 0; i < signs.size(); ++i) {
        const auto& picture = signs[i].picture;
        const auto& [kept, texture] = loaded.emplace_back(picture, texture_of(picture));
        [encoder setFragmentTexture:texture atIndex:VWTextureIndexPicture];
        [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip
                    vertexStart:0
                    vertexCount:4
                  instanceCount:1
                   baseInstance:i];
    }
    loaded_ = std::move(loaded);
}

id<MTLTexture> WaypointPass::texture_of(const std::shared_ptr<const SignPicture>& picture) {
    const auto known = std::ranges::find(loaded_, picture, &Loaded::picture);
    return known != loaded_.end() ? known->texture : PictureUpload::sign(device_, *picture);
}

}  // namespace vw::client
