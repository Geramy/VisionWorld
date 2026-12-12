#include <VWClientCore/Movement/PinchControls.hpp>

#include <gtest/gtest.h>

#include <numbers>

namespace vw::client {
namespace {

constexpr float kQuarterTurn = std::numbers::pi_v<float> / 2;

HeldPinches walking(std::uint32_t number, float x, float z) {
    return {.walking = Pinch{number, x, z}, .turning = {}};
}

HeldPinches turning(std::uint32_t number, float x) {
    return {.walking = {}, .turning = Pinch{number, x, 0}};
}

TEST(PinchControlsTest, FurtherIsFasterUpToAFullPush) {
    PinchControls controls;
    static_cast<void>(controls.read(walking(1, 5, 5), 0));
    EXPECT_NEAR(controls.read(walking(1, 5, 5 - PinchControls::kStillMetres), 0).forward, 0, 1e-4F);

    const auto halfway = (PinchControls::kStillMetres + PinchControls::kFullPushMetres) / 2;
    EXPECT_NEAR(controls.read(walking(1, 5, 5 - halfway), 0).forward, 0.5F, 1e-4F);
    EXPECT_NEAR(controls.read(walking(1, 5, 4), 0).forward, 1.0F, 1e-4F);
    EXPECT_NEAR(controls.read(walking(1, 6, 5), 0).right, 1.0F, 1e-4F);
    EXPECT_FLOAT_EQ(controls.read({}, 0).forward, 0);
}

TEST(PinchControlsTest, APushIsSeenFromWhereTheHeadFacedAtTheStart) {
    PinchControls controls;
    // Facing -x, so forward is towards -x.
    static_cast<void>(controls.read(walking(1, 0, 0), kQuarterTurn));
    EXPECT_NEAR(controls.read(walking(1, -1, 0), kQuarterTurn).forward, 1.0F, 1e-4F);
    // Looking elsewhere afterwards leaves the push as it was.
    EXPECT_NEAR(controls.read(walking(1, -1, 0), 0).forward, 1.0F, 1e-4F);
    EXPECT_NEAR(controls.read(walking(1, 0, -1), 0).right, 1.0F, 1e-4F);
}

TEST(PinchControlsTest, DraggingTurnsInStepsThatDoNotFlicker) {
    PinchControls controls;
    constexpr auto kStep = PinchControls::kMetresPerTurn;
    EXPECT_EQ(controls.read(turning(1, 0), 0).turns_right, 0);
    EXPECT_EQ(controls.read(turning(1, 1.1F * kStep), 0).turns_right, 1);
    EXPECT_EQ(controls.read(turning(1, 0.9F * kStep), 0).turns_right, 0);
    EXPECT_EQ(controls.read(turning(1, 3.1F * kStep), 0).turns_right, 2);
    EXPECT_EQ(controls.read(turning(1, 1.9F * kStep), 0).turns_right, -1);

    // A new pinch starts from its own place.
    EXPECT_EQ(controls.read(turning(2, 9), 0).turns_right, 0);
    EXPECT_EQ(controls.read(turning(2, 9 - 1.1F * kStep), 0).turns_right, -1);
}

}  // namespace
}  // namespace vw::client
