#pragma once

#include <simd/simd.h>

#include <cmath>

namespace vw::client {

/// A place in the player's view, like a mark on glasses; see FlatSpaces::view. It faces
/// them, and its directions to the right and up are a metre long.
struct ViewPlace {
    simd_float3 centre;
    simd_float3 right;
    simd_float3 up;

    /// `yaw` to the left and `pitch` upwards of the middle of the view, in radians.
    /// `roll` leans it to the left.
    [[nodiscard]] static ViewPlace at(float yaw, float pitch, float metres, float roll = 0.0F) {
        const auto turn = simd_mul(simd_mul(simd_quaternion(yaw, simd_float3{0, 1, 0}),
                                            simd_quaternion(pitch, simd_float3{1, 0, 0})),
                                   simd_quaternion(roll, simd_float3{0, 0, 1}));
        return {simd_act(turn, simd_float3{0, 0, -metres}), simd_act(turn, simd_float3{1, 0, 0}),
                simd_act(turn, simd_float3{0, 1, 0})};
    }

    [[nodiscard]] ViewPlace turned(const simd_float3x3& turn) const {
        return {simd_mul(turn, centre), simd_mul(turn, right), simd_mul(turn, up)};
    }

    /// On the way from this one to `to`, around the eyes.
    [[nodiscard]] ViewPlace towards(const ViewPlace& to, float share) const {
        const auto ahead = simd_normalize(simd_mix(simd_normalize(centre), simd_normalize(to.centre), simd_float3(share)));
        const auto upwards = simd_mix(up, to.up, simd_float3(share));
        const auto aside = simd_normalize(simd_cross(ahead, upwards));
        return {ahead * simd_length(centre), aside, simd_cross(aside, ahead)};
    }

    /// The same in one plane with all others at this distance, like ink on a screen.
    [[nodiscard]] static ViewPlace flat(float yaw, float pitch, float metres) {
        return {simd_float3{-std::tan(yaw), std::tan(pitch), -1} * metres, simd_float3{1, 0, 0},
                simd_float3{0, 1, 0}};
    }
};

}  // namespace vw::client
