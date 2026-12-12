#include <VWClient/Input/HandTracker.hpp>

#include <algorithm>
#include <optional>

namespace vw::client {
namespace {

std::optional<float> height_of(ar_hand_anchor_t hand) {
    if (!ar_trackable_anchor_is_tracked(hand)) {
        return std::nullopt;
    }
    return ar_anchor_get_origin_from_anchor_transform(hand).columns[3].y;
}

}  // namespace

HandTracker::~HandTracker() {
    if (session_ != nil) {
        ar_session_stop(session_);
    }
}

void HandTracker::start() {
    if (!ar_hand_tracking_provider_is_supported()) {
        return;
    }
    session_ = ar_session_create();
    provider_ = ar_hand_tracking_provider_create(ar_hand_tracking_configuration_create());
    left_ = ar_hand_anchor_create();
    right_ = ar_hand_anchor_create();
    ar_session_run(session_, ar_data_providers_create_with_data_providers(provider_, nil));
}

void HandTracker::read(BodyHeights& body) {
    if (provider_ == nil || !ar_hand_tracking_provider_get_latest_anchors(provider_, left_, right_)) {
        return;
    }
    body.left_hand = height_of(left_);
    body.right_hand = height_of(right_);
    body.hand_seconds =
        std::max(ar_anchor_get_timestamp(left_), ar_anchor_get_timestamp(right_));
}

}  // namespace vw::client
