#pragma once

#include <VWClientCore/Body/ArmReach.hpp>
#include <VWClientCore/Body/Gaze.hpp>
#include <VWClientCore/Body/HeldHand.hpp>
#include <VWClientCore/Body/Posture.hpp>
#include <VWShared/Avatar/BodyPose.hpp>
#include <VWShared/Avatar/TrackedBody.hpp>

#include <optional>

namespace vw::client {

/// Puts the real head and hands of someone into a pose that was made up, and finds back,
/// shoulders and elbows for them.
class UpperBody {
public:
    explicit UpperBody(const BodyShape& shape);

    /// Null while nothing is known of them. Then everything goes back to the pose that was
    /// made up, softly.
    void advance(const avatar::TrackedBody* tracked, float seconds);

    void hold_head(Gaze& gaze) const;
    /// Before the legs.
    void bend_back(avatar::BodyPose& pose, Posture::Hips& hips) const;
    /// After the legs, as these say where the hips really are.
    void reach(avatar::BodyPose& pose, const Posture::Hips& hips);

private:
    [[nodiscard]] std::optional<avatar::TrackedHand> fitted(std::optional<avatar::TrackedHand> hand) const;

    BodyShape shape_;
    /// Metres of this body for each metre of a person of life size.
    float size_;
    Posture posture_;
    HeldHand left_hand_;
    HeldHand right_hand_;
    ArmReach left_arm_;
    ArmReach right_arm_;
};

}  // namespace vw::client
