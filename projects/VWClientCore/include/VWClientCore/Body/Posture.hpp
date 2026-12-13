#pragma once

#include <VWClientCore/Body/BodyShape.hpp>
#include <VWClientCore/Body/HeldHand.hpp>
#include <VWShared/Avatar/BodyPose.hpp>
#include <VWShared/Avatar/TrackedBody.hpp>

#include <optional>

namespace vw::client {

/// Bends the back so that the head is where the headset is: people bow, lean to a side and
/// crouch. Without a tracked head it changes nothing.
class Posture {
public:
    explicit Posture(const BodyShape& shape);

    /// Places in `body` are those of a person of life size; see TrackedBody. Null while
    /// nothing is known.
    void advance(const avatar::TrackedBody* body, float seconds);

    /// How much of the tracked head counts, from 0 to 1.
    [[nodiscard]] float share() const { return body::smooth(0.0F, 1.0F, share_); }
    /// Against the body. Only of use while share() is not 0.
    [[nodiscard]] const avatar::Rotation& head() const { return head_; }

    struct Hips {
        avatar::Vector3 place;
        avatar::Rotation turn;
    };
    /// Changes what the steps and the breath made of hips, back, neck and head. The `hands`
    /// take the shoulders along.
    void write_to(avatar::BodyPose& pose, Hips& hips, const HeldHand& left, const HeldHand& right) const;

private:
    [[nodiscard]] float shoulders_turned(const HeldHand& left, const HeldHand& right) const;

    BodyShape shape_;
    /// From the joint of the head to the middle of the eyes.
    avatar::Vector3 to_eyes_;
    avatar::Vector3 eyes_;
    avatar::Rotation head_;
    float share_ = 0.0F;
};

}  // namespace vw::client
