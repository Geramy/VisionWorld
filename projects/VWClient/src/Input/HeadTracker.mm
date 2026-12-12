#include <VWClient/Input/HeadTracker.hpp>

#include <TargetConditionals.h>

#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

/// A headset measures from the floor. The simulator reports the head at height
/// zero, which would leave the eyes inside the ground.
constexpr float kMissingEyeHeight = TARGET_OS_SIMULATOR ? 1.6F : 0.0F;

/// Nobody turns their head in the simulator either. "-HeadPitch 30 -HeadYaw 90"
/// looks up and to the left, in degrees.
simd_float4x4 look_direction() {
    if (!TARGET_OS_SIMULATOR) {
        return matrix_identity_float4x4;
    }
    NSUserDefaults* options = NSUserDefaults.standardUserDefaults;
    constexpr auto kRadians = std::numbers::pi_v<float> / 180.0F;
    const auto yaw = simd_quaternion([options floatForKey:@"HeadYaw"] * kRadians,
                                     simd_float3{0, 1, 0});
    const auto pitch = simd_quaternion([options floatForKey:@"HeadPitch"] * kRadians,
                                       simd_float3{1, 0, 0});
    return simd_matrix4x4(simd_mul(yaw, pitch));
}

PlayerStance stance_of(const simd_float4x4& world_from_head) {
    const auto up = world_from_head.columns[1];
    const auto forward = -world_from_head.columns[2];
    // Someone who looks at their feet still faces where the top of the head points.
    const auto facing = forward - up * forward.y;
    return {world_from_head.columns[3].x, world_from_head.columns[3].z,
            std::atan2(-facing.x, -facing.z)};
}

}  // namespace

HeadTracker::HeadTracker()
    : session_(ar_session_create()),
      provider_(ar_world_tracking_provider_create(ar_world_tracking_configuration_create())),
      look_direction_(look_direction()) {
    ar_session_run(session_, ar_data_providers_create_with_data_providers(provider_, nil));
}

HeadTracker::~HeadTracker() {
    ar_session_stop(session_);
}

simd_float4x4 HeadTracker::place(cp_drawable_t drawable) {
    const auto timing = cp_drawable_get_frame_timing(drawable);
    const auto shown_at = cp_time_to_cf_time_interval(cp_frame_timing_get_presentation_time(timing));

    const auto anchor = ar_device_anchor_create();
    const auto status =
        ar_world_tracking_provider_query_device_anchor_at_timestamp(provider_, shown_at, anchor);
    if (status != ar_device_anchor_query_status_success) {
        return matrix_identity_float4x4;
    }
    cp_drawable_set_device_anchor(drawable, anchor);
    auto world_from_head = ar_anchor_get_origin_from_anchor_transform(anchor);
    world_from_head.columns[3].y += kMissingEyeHeight;
    world_from_head = simd_mul(world_from_head, look_direction_);
    stance_ = stance_of(world_from_head);
    return world_from_head;
}

}  // namespace vw::client
