#include <VWClientCore/Body/RealHands.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

constexpr float kFrame = 0.1F;

HandJoints hand_at(const avatar::Vector3& place) {
    HandJoints joints;
    joints.wrist = place;
    return joints;
}

class RealHandsTest : public testing::Test {
protected:
    void wait(const BodyUnderHead::Hands& hands, int frames) {
        for (int frame = 0; frame < frames; ++frame) {
            real_.advance(head_, hands, kFrame);
        }
    }
    RealHands real_;
    BodyUnderHead::Head head_{.eyes = {0.0F, 1.6F, 0.0F}, .turn = {}};
};

TEST_F(RealHandsTest, AreMissedWhenOneIsLostBeforeTheEyes) {
    wait({.left = hand_at({0.0F, 1.5F, -0.5F}), .right = std::nullopt}, 5);
    EXPECT_FALSE(real_.are_missed());
    wait({}, 5);
    EXPECT_FALSE(real_.are_missed());
    wait({}, 10);
    EXPECT_TRUE(real_.are_missed());
    wait({.left = hand_at({0.0F, 1.5F, -0.5F}), .right = std::nullopt}, 1);
    EXPECT_FALSE(real_.are_missed());
}

TEST_F(RealHandsTest, AreNotMissedWhenTheyHangDown) {
    wait({.left = std::nullopt, .right = hand_at({0.2F, 0.8F, 0.0F})}, 5);
    wait({}, 50);
    EXPECT_FALSE(real_.are_missed());
}

}  // namespace
}  // namespace vw::client
