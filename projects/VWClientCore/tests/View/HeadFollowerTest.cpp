#include <VWClientCore/View/HeadFollower.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

constexpr float kDegree = std::numbers::pi_v<float> / 180.0F;
constexpr float kFrame = 1.0F / 90.0F;

constexpr HeadFollower::Settings kUpperRight{.yaw = -17 * kDegree,
                                             .pitch = 10 * kDegree,
                                             .metres = 1.75F,
                                             .still_yaw = -11 * kDegree,
                                             .still_pitch = 6 * kDegree,
                                             .still_radius = 19 * kDegree};

HeadPose facing(float yaw_degrees, float pitch_degrees = 0.0F) {
    return {0.0F, 1.6F, 0.0F, yaw_degrees * kDegree, pitch_degrees * kDegree};
}

FollowedPlace after(HeadFollower& follower, const HeadPose& head, float seconds) {
    for (auto passed = 0.0F; passed < seconds; passed += kFrame) {
        follower.follow(head, kFrame);
    }
    return follower.place();
}

float moved(const FollowedPlace& from, const FollowedPlace& to) {
    return std::hypot(to.x - from.x, to.y - from.y, to.z - from.z);
}

TEST(HeadFollowerTest, BeginsAtRestToTheUpperRight) {
    HeadFollower follower{kUpperRight};
    const auto place = follower.follow(facing(0), kFrame);
    EXPECT_GT(place.x, 0.4F);
    EXPECT_GT(place.y, 1.8F);
    EXPECT_LT(place.z, -1.6F);
    EXPECT_NEAR(std::hypot(place.x, place.y - 1.6F, place.z), 1.75F, 1e-4F);
}

TEST(HeadFollowerTest, DoesNotMoveWithATremblingHead) {
    HeadFollower follower{kUpperRight};
    const auto start = follower.follow(facing(0), kFrame);
    for (int i = 0; i < 2000; ++i) {
        const auto t = static_cast<float>(i);
        auto head = facing(3.0F * std::sin(t * 0.9F), 2.0F * std::sin(t * 1.7F));
        head.x = 0.03F * std::sin(t * 0.3F);
        head.y += 0.02F * std::cos(t * 0.7F);
        EXPECT_EQ(moved(start, follower.follow(head, kFrame)), 0.0F);
    }
}

TEST(HeadFollowerTest, StaysWhenTheHeadTurnsToLookAtIt) {
    HeadFollower follower{kUpperRight};
    const auto start = follower.follow(facing(0), kFrame);
    EXPECT_EQ(moved(start, after(follower, facing(-17, 10), 2.0F)), 0.0F);
}

TEST(HeadFollowerTest, ComesAlongWhenTheHeadTurnsAwayAndThenRests) {
    HeadFollower follower{kUpperRight};
    follower.follow(facing(0), kFrame);
    const auto there = after(follower, facing(90), 3.0F);
    EXPECT_NEAR(there.yaw / kDegree, 73.0F, 0.6F);
    EXPECT_EQ(moved(there, after(follower, facing(91), 1.0F)), 0.0F);
}

TEST(HeadFollowerTest, TakesTheShortWayAroundBehind) {
    HeadFollower follower{kUpperRight};
    follower.follow(facing(179), kFrame);
    auto turned = 0.0F;
    auto before = follower.place().yaw;
    for (int i = 0; i < 300; ++i) {
        const auto now = follower.follow(facing(-120), kFrame).yaw;
        turned += std::abs(now - before);
        before = now;
    }
    EXPECT_NEAR(turned / kDegree, 61.0F, 1.0F);
}

TEST(HeadFollowerTest, SpeedsUpAndSlowsDownSoftly) {
    HeadFollower follower{kUpperRight};
    auto before = follower.follow(facing(0), kFrame).yaw;
    auto speed = 0.0F;
    for (int i = 0; i < 400; ++i) {
        const auto yaw = follower.follow(facing(60), kFrame).yaw;
        const auto new_speed = (yaw - before) / kFrame;
        EXPECT_GE(new_speed, -1e-3F) << "it swung past its place";
        EXPECT_LT(std::abs(new_speed - speed), 0.2F) << "it jerked in frame " << i;
        before = yaw;
        speed = new_speed;
    }
}

TEST(HeadFollowerTest, GoesTheSameWayAtAnyFrameRate) {
    HeadFollower slow{kUpperRight};
    HeadFollower fast{kUpperRight};
    slow.follow(facing(0), kFrame);
    fast.follow(facing(0), kFrame);
    for (int i = 0; i < 9; ++i) {
        slow.follow(facing(60), 1.0F / 30.0F);
    }
    for (int i = 0; i < 36; ++i) {
        fast.follow(facing(60), 1.0F / 120.0F);
    }
    EXPECT_NEAR(slow.place().yaw, fast.place().yaw, 1e-3F);
}

TEST(HeadFollowerTest, KeepsItsDistanceFromSomeoneWhoWalks) {
    HeadFollower follower{kUpperRight};
    auto head = facing(0);
    follower.follow(head, kFrame);
    head.z = -3.0F;
    const auto place = after(follower, head, 3.0F);
    EXPECT_NEAR(std::hypot(place.x, place.y - 1.6F, place.z + 3.0F), 1.75F, 0.01F);
}

TEST(HeadFollowerTest, NeverHangsOverheadOrAtTheFeet) {
    HeadFollower follower{kUpperRight};
    follower.follow(facing(0), kFrame);
    EXPECT_LE(after(follower, facing(0, 85), 3.0F).pitch, kUpperRight.highest + 0.01F);
    EXPECT_GE(after(follower, facing(0, -85), 3.0F).pitch, kUpperRight.lowest - 0.01F);
}

}  // namespace
}  // namespace vw::client
