#include <VWClientCore/Movement/Heading.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

constexpr float kDegree = std::numbers::pi_v<float> / 180.0F;

/// Turns a head that faces -z: first it tilts, then looks up, then turns left.
float heading_after(float yaw, float pitch, float tilt) {
    const auto turned = [&](Direction v) {
        v = {v.x * std::cos(tilt) - v.y * std::sin(tilt), v.x * std::sin(tilt) + v.y * std::cos(tilt), v.z};
        v = {v.x, v.y * std::cos(pitch) - v.z * std::sin(pitch),
             v.y * std::sin(pitch) + v.z * std::cos(pitch)};
        return Direction{v.x * std::cos(yaw) + v.z * std::sin(yaw), v.y,
                         v.z * std::cos(yaw) - v.x * std::sin(yaw)};
    };
    return Heading::of(turned({0, 0, -1}), turned({0, 1, 0}));
}

TEST(HeadingTest, OnlyTurningCounts) {
    for (const auto yaw : {-150.0F, -40.0F, 0.0F, 25.0F, 90.0F}) {
        for (const auto pitch : {-50.0F, -20.0F, 0.0F, 30.0F, 50.0F}) {
            for (const auto tilt : {-25.0F, 0.0F, 25.0F}) {
                EXPECT_NEAR(heading_after(yaw * kDegree, pitch * kDegree, tilt * kDegree) / kDegree, yaw,
                            0.01F)
                    << pitch << " up, tilted by " << tilt;
            }
        }
    }
}

TEST(HeadingTest, HoldsWhenLookingStraightUpOrDown) {
    for (const auto pitch : {-100.0F, -90.0F, -70.0F, 70.0F, 90.0F, 100.0F}) {
        EXPECT_NEAR(heading_after(40 * kDegree, pitch * kDegree, 0) / kDegree, 40.0F, 0.01F) << pitch;
    }
}

}  // namespace
}  // namespace vw::client
