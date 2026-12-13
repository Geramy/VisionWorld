#include <VWClient/Input/HandTracker.hpp>

#include <algorithm>
#include <array>
#include <optional>
#include <utility>

namespace vw::client {
namespace {

std::optional<float> height_of(ar_hand_anchor_t hand) {
    if (!ar_trackable_anchor_is_tracked(hand)) {
        return std::nullopt;
    }
    return ar_anchor_get_origin_from_anchor_transform(hand).columns[3].y;
}

/// The knuckle, the next two joints and the tip, in the order of HandJoints.
constexpr std::array<std::array<ar_hand_skeleton_joint_name_t, 4>, 5> kFingers{{
    {ar_hand_skeleton_joint_name_index_finger_knuckle, ar_hand_skeleton_joint_name_index_finger_intermediate_base,
     ar_hand_skeleton_joint_name_index_finger_intermediate_tip, ar_hand_skeleton_joint_name_index_finger_tip},
    {ar_hand_skeleton_joint_name_middle_finger_knuckle, ar_hand_skeleton_joint_name_middle_finger_intermediate_base,
     ar_hand_skeleton_joint_name_middle_finger_intermediate_tip, ar_hand_skeleton_joint_name_middle_finger_tip},
    {ar_hand_skeleton_joint_name_ring_finger_knuckle, ar_hand_skeleton_joint_name_ring_finger_intermediate_base,
     ar_hand_skeleton_joint_name_ring_finger_intermediate_tip, ar_hand_skeleton_joint_name_ring_finger_tip},
    {ar_hand_skeleton_joint_name_little_finger_knuckle, ar_hand_skeleton_joint_name_little_finger_intermediate_base,
     ar_hand_skeleton_joint_name_little_finger_intermediate_tip, ar_hand_skeleton_joint_name_little_finger_tip},
    {ar_hand_skeleton_joint_name_thumb_knuckle, ar_hand_skeleton_joint_name_thumb_intermediate_base,
     ar_hand_skeleton_joint_name_thumb_intermediate_tip, ar_hand_skeleton_joint_name_thumb_tip},
}};

std::optional<HandJoints> joints_of(ar_hand_anchor_t hand) {
    const auto skeleton = ar_hand_anchor_get_hand_skeleton(hand);
    if (!ar_trackable_anchor_is_tracked(hand) || skeleton == nil) {
        return std::nullopt;
    }
    const auto room_from_hand = ar_anchor_get_origin_from_anchor_transform(hand);
    const auto place = [&](ar_hand_skeleton_joint_name_t name) {
        const auto joint = ar_hand_skeleton_get_joint_named(skeleton, name);
        const auto there =
            simd_mul(room_from_hand, ar_skeleton_joint_get_anchor_from_joint_transform(joint).columns[3]);
        return avatar::Vector3{there.x, there.y, there.z};
    };
    HandJoints joints{.elbow = place(ar_hand_skeleton_joint_name_forearm_arm),
                      .wrist = place(ar_hand_skeleton_joint_name_wrist),
                      .fingers = {}};
    for (std::size_t finger = 0; finger < kFingers.size(); ++finger) {
        std::ranges::transform(kFingers[finger], joints.fingers[finger].begin(), place);
    }
    return joints;
}

}  // namespace

HandTracker::~HandTracker() {
    if (session_ != nil) {
        ar_session_stop(session_);
    }
}

void HandTracker::start() {
    if (std::exchange(was_started_, true) || !ar_hand_tracking_provider_is_supported()) {
        return;
    }
    session_ = ar_session_create();
    provider_ = ar_hand_tracking_provider_create(ar_hand_tracking_configuration_create());
    left_ = ar_hand_anchor_create();
    right_ = ar_hand_anchor_create();
    soon_left_ = ar_hand_anchor_create();
    soon_right_ = ar_hand_anchor_create();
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

bool HandTracker::is_running() const {
    return provider_ != nil && ar_data_provider_get_state(provider_) == ar_data_provider_state_running;
}

BodyUnderHead::Hands HandTracker::at(double moment) {
    if (!is_running() || ar_hand_tracking_provider_query_anchors_at_timestamp(provider_, moment, soon_left_, soon_right_) !=
                             ar_hand_anchor_query_status_success) {
        return {};
    }
    return {joints_of(soon_left_), joints_of(soon_right_)};
}

}  // namespace vw::client
