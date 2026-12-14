#include <VWClientCore/Waypoints/WaypointPress.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>
#include <vector>

namespace vw::client {
namespace {

constexpr auto kDegree = HudSpots::kDegree;
constexpr Waypoint::Id kUpper{WaypointKind::Land, 7};
constexpr Waypoint::Id kLower{WaypointKind::Friend, 8};

class WaypointPressTest : public testing::Test {
protected:
    static Pinch pinch(std::uint32_t number, float yaw, float pitch) {
        const Ray ray{{1, 1.5F, 2},
                      {-std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)}};
        return {.number = number, .ray = ray};
    }

    std::optional<Waypoint::Id> press(const std::optional<Pinch>& pinch, float seconds = 0.1F) {
        const WaypointPress::Sign sign{
            .eyes = {1, 1.5F, 2}, .yaw = 40 * kDegree, .pitch = 8 * kDegree, .half_width = 6 * kDegree};
        const std::vector<WaypointPress::Line> lines{{kUpper, sign.line(1)}, {kLower, sign.line(0)}};
        pinches_.update({.walking = std::nullopt, .other = pinch});
        const auto pressed = press_.update(pinches_, lines, seconds);
        return pressed ? std::optional{pressed->id} : std::nullopt;
    }

    PinchClaims pinches_;
    WaypointPress press_;
};

TEST_F(WaypointPressTest, TellsTheLineThatTheEyesWereOn) {
    EXPECT_FALSE(press(pinch(1, 43 * kDegree, 8.5F * kDegree)));
    EXPECT_FALSE(pinches_.unclaimed().other) << "nobody walks with it";
    EXPECT_EQ(press(std::nullopt), kLower) << "when it ends";
    EXPECT_FALSE(press(std::nullopt)) << "once";
    press(pinch(2, 38 * kDegree, 11 * kDegree));
    EXPECT_EQ(press(std::nullopt), kUpper);
}

TEST_F(WaypointPressTest, LeavesPinchesBesideIt) {
    for (const auto& [yaw, pitch] : {std::pair{55.0F, 8.0F}, {40.0F, -5.0F}, {40.0F, 20.0F}, {220.0F, 8.0F}}) {
        press(pinch(1, yaw * kDegree, pitch * kDegree));
        EXPECT_TRUE(pinches_.unclaimed().other);
        EXPECT_FALSE(press(std::nullopt));
    }
}

TEST(WaypointButtonTest, TheCentreOfTheViewSelectsTheSameSign) {
    const HeadPose head{.x = 1, .y = 1.5F, .z = 2, .yaw = 40 * kDegree, .pitch = 8 * kDegree};
    const WaypointPress::Sign sign{
        .eyes = {head.x, head.y, head.z}, .yaw = head.yaw, .pitch = head.pitch, .half_width = 6 * kDegree};
    const std::vector<WaypointPress::Line> lines{{kUpper, sign.line(1)}, {kLower, sign.line(0)}};
    const auto aimed = WaypointPress::looked_at(Ray::ahead_of(head), lines);
    ASSERT_TRUE(aimed);
    EXPECT_EQ(aimed->id, kLower);

    auto missed = head;
    missed.yaw += 35 * kDegree;
    EXPECT_FALSE(WaypointPress::looked_at(Ray::ahead_of(missed), lines));
    EXPECT_FALSE(WaypointPress::looked_at(Ray::ahead_of(head), {}));
}

TEST_F(WaypointPressTest, TheHandThatWalksGoesOnWalking) {
    auto walking = pinch(1, 40 * kDegree, 8 * kDegree);
    walking.use = PinchUse::Moves;
    for (int frame = 0; frame < 20; ++frame) {
        EXPECT_FALSE(press(walking, 0.02F));
    }
    EXPECT_TRUE(pinches_.unclaimed().other);
    EXPECT_FALSE(press(std::nullopt));
}

}  // namespace
}  // namespace vw::client
