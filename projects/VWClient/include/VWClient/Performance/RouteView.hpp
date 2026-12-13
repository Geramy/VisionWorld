#pragma once

#include <VWClient/Performance/EyeTargets.hpp>
#include <VWClient/Performance/RouteStop.hpp>
#include <VWClient/Render/FrameParts.hpp>

namespace vw::client {

/// Where the eyes are at a stop of the route, and the light and weather there.
class RouteView {
public:
    [[nodiscard]] static VWSceneUniforms uniforms(const RouteStop& stop, FrameParts parts,
                                                  EyeTargets::Size size);

    /// How the head is turned.
    [[nodiscard]] static simd_float4x4 turned(const RouteStop& stop);
    [[nodiscard]] static simd_float4x4 world_from_head(const RouteStop& stop);
    [[nodiscard]] static float ground_height(const RouteStop& stop);
    /// How much higher the land lies there than PreviewTerrain says.
    [[nodiscard]] static float lift(const RouteStop& stop);

    /// 0 is the left eye.
    [[nodiscard]] static simd_float4x4 head_from_eye(std::size_t eye);
    /// 100 degrees wide, or what a headset shows; see HeadsetEyes.
    [[nodiscard]] static simd_float4x4 projection(EyeTargets::Size size, std::size_t eye);
};

}  // namespace vw::client
