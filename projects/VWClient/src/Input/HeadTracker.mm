#include <VWClient/Input/HeadTracker.hpp>

#include <TargetConditionals.h>

namespace vw::client {
namespace {

/// A headset measures from the floor. The simulator reports the head at height
/// zero, which would leave the eyes inside the ground.
constexpr float kMissingEyeHeight = TARGET_OS_SIMULATOR ? 1.6F : 0.0F;

}  // namespace

HeadTracker::HeadTracker()
    : session_(ar_session_create()),
      provider_(ar_world_tracking_provider_create(ar_world_tracking_configuration_create())) {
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
    return world_from_head;
}

}  // namespace vw::client
