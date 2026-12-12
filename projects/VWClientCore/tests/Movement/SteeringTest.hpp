#pragma once

#include <VWClientCore/Movement/PinchControls.hpp>
#include <VWClientCore/Movement/Walker.hpp>

#include "FlatGround.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace vw::client {

inline constexpr float kDegree = std::numbers::pi_v<float> / 180.0F;
inline constexpr float kFrameSeconds = 1.0F / 90.0F;
inline constexpr float kNeck = 1.4F;

/// Someone who holds a pinch while they look around or turn their body.
class SteeringTest : public testing::Test {
protected:
    /// Moves head and hand evenly to new places, then lets the speed settle.
    void move_to(const PlayerStance& head, const Pinch& hand, float seconds = 1.0F) {
        const auto frames = static_cast<int>(seconds / kFrameSeconds);
        const auto from_head = head_;
        const auto from = hand_;
        for (int frame = 1; frame <= frames; ++frame) {
            const auto share = static_cast<float>(frame) / static_cast<float>(frames);
            step({std::lerp(from_head.x, head.x, share), std::lerp(from_head.z, head.z, share),
                  std::lerp(from_head.yaw, head.yaw, share)},
                 {1, std::lerp(from.x, hand.x, share), std::lerp(from.y, hand.y, share),
                  std::lerp(from.z, hand.z, share)});
        }
    }

    /// The whole body turns on the spot and takes the hand along, some time after the head.
    void turn_body(float angle, int frames_late = 0) {
        constexpr int kFrames = 90;
        const auto start = head_;
        const auto hand = hand_;
        const auto turned_by = [&](int frame) {
            const auto share = static_cast<float>(std::clamp(frame, 0, kFrames)) / kFrames;
            return angle * share * share * (3.0F - 2.0F * share);
        };
        for (int frame = 1; frame <= kFrames + frames_late; ++frame) {
            const auto part = turned_by(frame - frames_late);
            const auto x = hand.x - start.x;
            const auto z = hand.z - start.z;
            step({start.x, start.z, start.yaw + turned_by(frame)},
                 {1, start.x + x * std::cos(part) + z * std::sin(part), 1,
                  start.z + z * std::cos(part) - x * std::sin(part)});
        }
    }

    void step(const PlayerStance& head, const Pinch& hand) {
        head_ = head;
        hand_ = hand;
        if (++frames_ % frames_per_report_ == 0) {
            reported_ = hand;
        }
        input_ = controls_.read(reported_, {head, neck_}, kFrameSeconds);
        fastest_ = std::max(fastest_, std::hypot(input_.right, input_.forward));
        const auto before = walker_.room();
        walker_.step(input_, head, kFrameSeconds);
        const auto x = walker_.room().x() - before.x();
        const auto z = walker_.room().z() - before.z();
        direction_ = std::atan2(-x, -z);
    }

    /// Which way they walk, as a yaw in degrees, once the speed has settled.
    float walking_direction() {
        for (int frame = 0; frame < 180; ++frame) {
            step(head_, hand_);
        }
        return direction_ / kDegree;
    }

    static constexpr Pinch kHandAtRest{1, 0.2F, 1, -0.4F};
    static constexpr Pinch kHandPushed{1, 0.2F, 1, -0.6F};

    FlatGround flat_;
    Walker<FlatGround> walker_{flat_};
    PinchControls controls_;
    PlayerStance head_;
    Pinch hand_ = kHandAtRest;
    Pinch reported_ = kHandAtRest;
    int frames_ = 0;
    int frames_per_report_ = 1;
    WalkInput input_;
    float neck_ = kNeck;
    float fastest_ = 0.0F;
    float direction_ = 0.0F;
};

}  // namespace vw::client
