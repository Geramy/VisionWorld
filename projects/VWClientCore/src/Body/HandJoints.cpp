#include <VWClientCore/Body/HandJoints.hpp>

namespace vw::client {

using namespace body;

namespace {

constexpr std::size_t kIndex = 0;
constexpr std::size_t kMiddle = 1;
constexpr std::size_t kLittle = 3;
/// From the wrist to the middle knuckle, and from the first knuckle to the last.
constexpr float kShortestPalm = 0.03F;
constexpr float kNarrowestPalm = 0.02F;

template <typename Change>
HandJoints changed(const HandJoints& joints, const Change& change) {
    HandJoints result{.elbow = change(joints.elbow), .wrist = change(joints.wrist), .fingers = joints.fingers};
    for (auto& finger : result.fingers) {
        for (auto& joint : finger) {
            joint = change(joint);
        }
    }
    return result;
}

}  // namespace

HandJoints HandJoints::seen_from(const Vector3& place, const Rotation& turn) const {
    const auto back = turn.inverse();
    return changed(*this, [&](const Vector3& joint) { return back.turn(joint - place); });
}

std::optional<avatar::TrackedHand> HandJoints::as_hand(BodyShape::Side side) const {
    const bool is_left = side == BodyShape::Side::Left;
    const auto left = is_left ? *this : changed(*this, [](const Vector3& joint) { return mirrored(joint); });
    const auto along = left.fingers[kMiddle][0] - left.wrist;
    const auto across = left.fingers[kIndex][0] - left.fingers[kLittle][0];
    const auto out = cross(across, along);
    if (!(length(along) > kShortestPalm) || !(length(out) > kNarrowestPalm * length(along))) {
        return std::nullopt;
    }
    const auto turn = turn_frame({1.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F}, unit(along), unit(out));
    const auto in_hand = left.seen_from(left.wrist, turn);
    return avatar::TrackedHand{.wrist = wrist,
                               .turn = is_left ? turn : mirrored(turn),
                               .to_elbow = elbow - wrist,
                               .fingers = FingerBends::of(in_hand.fingers)};
}

}  // namespace vw::client
