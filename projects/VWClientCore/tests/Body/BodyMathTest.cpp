#include <VWClientCore/Body/BodyMath.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using avatar::Vector3;

constexpr Vector3 kAlong{0.0F, -1.0F, 0.0F};
constexpr Vector3 kSide{1.0F, 0.0F, 0.0F};

void expect_near(const Vector3& a, const Vector3& b) {
    EXPECT_LT(body::length(a - b), 0.001F) << a.x << ' ' << a.y << ' ' << a.z;
}

/// Turns the pair of directions all the way round its first one, in steps of 15 degrees.
TEST(BodyMathTest, ATurnedFrameTakesBothDirectionsAlong) {
    const auto new_along = body::unit(Vector3{0.3F, -0.8F, 0.5F});
    const auto level = body::unit(body::cross(new_along, {0.0F, 0.0F, 1.0F}));
    const auto across = body::cross(new_along, level);
    for (int degrees = 0; degrees < 360; degrees += 15) {
        const auto angle = body::degrees(static_cast<float>(degrees));
        const auto new_side = level * std::cos(angle) + across * std::sin(angle);
        const auto turn = body::turn_frame(kAlong, kSide, new_along, new_side);
        expect_near(turn.turn(kAlong), new_along);
        expect_near(turn.turn(kSide), new_side);
    }
}

TEST(BodyMathTest, AFrameMayTurnHalfWayRound) {
    const auto turn = body::turn_frame(kAlong, kSide, kAlong, kSide * -1.0F);
    expect_near(turn.turn(kAlong), kAlong);
    expect_near(turn.turn(kSide), kSide * -1.0F);
}

}  // namespace
}  // namespace vw::client
