#pragma once

#include <simd/simd.h>

namespace vw::client {

/// A place that is fixed in the player's view, like a mark on glasses: its middle in the
/// world, and its directions to the right and up, each a metre long. It must come from
/// the same head pose as the frame, or it trembles.
struct ViewPlace {
    simd_float3 centre;
    simd_float3 right;
    simd_float3 up;

    /// `yaw` to the left and `pitch` upwards of the middle of the view, in radians.
    [[nodiscard]] static ViewPlace at(const simd_float4x4& world_from_head, float yaw, float pitch,
                                      float metres) {
        const auto turn = simd_mul(simd_quaternion(yaw, simd_float3{0, 1, 0}),
                                   simd_quaternion(pitch, simd_float3{1, 0, 0}));
        const auto in_world = [&](simd_float3 direction) {
            return simd_mul(world_from_head, simd_make_float4(simd_act(turn, direction), 0)).xyz;
        };
        return {world_from_head.columns[3].xyz + in_world(simd_float3{0, 0, -metres}),
                in_world(simd_float3{1, 0, 0}), in_world(simd_float3{0, 1, 0})};
    }
};

}  // namespace vw::client
