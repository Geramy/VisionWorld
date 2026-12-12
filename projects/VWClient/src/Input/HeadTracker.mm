#include <VWClient/Input/HeadTracker.hpp>

namespace vw::client {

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
    return ar_anchor_get_origin_from_anchor_transform(anchor);
}

}  // namespace vw::client
