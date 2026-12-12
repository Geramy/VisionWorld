#pragma once

#include <simd/simd.h>

namespace vw::client {

/// A place in the player's view, like a mark on glasses; see FlatSpaces::view. It faces
/// them, and its directions to the right and up are a metre long.
struct ViewPlace {
    simd_float3 centre;
    simd_float3 right;
    simd_float3 up;

    /// `yaw` to the left and `pitch` upwards of the middle of the view, in radians.
    [[nodiscard]] static ViewPlace at(float yaw, float pitch, float metres) {
        const auto turn = simd_mul(simd_quaternion(yaw, simd_float3{0, 1, 0}),
                                   simd_quaternion(pitch, simd_float3{1, 0, 0}));
        return {simd_act(turn, simd_float3{0, 0, -metres}), simd_act(turn, simd_float3{1, 0, 0}),
                simd_act(turn, simd_float3{0, 1, 0})};
    }
};

}  // namespace vw::client
