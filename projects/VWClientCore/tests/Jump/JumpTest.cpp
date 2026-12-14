#include <VWClientCore/Jump/JumpControls.hpp>
#include <VWClientCore/Jump/NeckHeight.hpp>
#include <VWClientCore/Movement/StickControls.hpp>
#include <VWClientCore/Movement/Walker.hpp>

#include "../Movement/FlatGround.hpp"
#include "BodyMoves.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

constexpr float kFrameSeconds = 1.0F / 90.0F;
constexpr float kStanding = 1.45F;
constexpr PlayerStance kInRoom{};

TEST(NeckHeightTest, StaysPutWhenNodding) {
    const auto level = NeckHeight::of(kStanding, {0, 0, -1}, {0, 1, 0});
    for (const auto pitch : {-0.9F, -0.4F, 0.3F, 0.8F}) {
        const Direction forward{0, std::sin(pitch), -std::cos(pitch)};
        const Direction up{0, std::cos(pitch), std::sin(pitch)};
        const auto eyes = kStanding + NeckHeight::kForwardMetres * forward.y +
                          NeckHeight::kUpMetres * (up.y - 1.0F);
        EXPECT_NEAR(NeckHeight::of(eyes, forward, up), level, 1e-5F);
    }
}

class JumpTest : public testing::Test {
protected:
    void step(const WalkInput& input) {
        walker_.step(input, kInRoom, kFrameSeconds);
        highest_ = std::max(highest_, walker_.metres_up());
    }

    FlatGround flat_;
    Walker<FlatGround> walker_{flat_};
    float highest_ = 0.0F;
};

TEST_F(JumpTest, GoesUpOnceAndLandsOnTheGround) {
    step({.jump = {.jumps = true}});
    int frames = 1;
    for (; walker_.metres_up() > 0.0F; ++frames) {
        // Asking again in the air changes nothing.
        step({.jump = {.jumps = frames == 30}});
    }
    EXPECT_NEAR(highest_, JumpArc::height(1.0F), 0.01F);
    EXPECT_NEAR(static_cast<float>(frames) * kFrameSeconds, JumpArc::seconds(1.0F), 0.03F);
    EXPECT_FLOAT_EQ(walker_.room().height(), 0.0F);

    highest_ = 0.0F;
    walker_.set_scale(4.0F);
    step({.jump = {.jumps = true}});
    while (walker_.metres_up() > 0.0F) {
        step({});
    }
    EXPECT_NEAR(highest_, 3.0F, 0.02F);
}

TEST_F(JumpTest, OnlyOneFreshControllerPressAddsAnArcBeforeLanding) {
    StickControls stick;
    const auto press = [&](bool held) {
        const auto fresh = stick.fresh_jump({.is_jumping = held});
        step({.jump = {.jumps = fresh, .controller_press = fresh}});
    };
    press(true);
    for (int frame = 1; frame < 34; ++frame) {
        press(true);
        ASSERT_FALSE(walker_.second_jump());
    }
    press(false);
    const auto takeoff = walker_.metres_up();
    press(true);
    ASSERT_TRUE(walker_.second_jump());
    EXPECT_GT(walker_.metres_up(), takeoff);

    for (int frame = 0; frame < 180 && walker_.metres_up() > 0.0F; ++frame) {
        press(frame % 2 == 0);
    }
    EXPECT_NEAR(highest_, takeoff + JumpArc::height(1.0F), 0.01F);
    EXPECT_FLOAT_EQ(walker_.metres_up(), 0);
    EXPECT_FALSE(walker_.second_jump());

    press(false);
    press(true);
    press(false);
    press(true);
    EXPECT_TRUE(walker_.second_jump());
    walker_.put_at(kInRoom, 0, 0);
    EXPECT_FALSE(walker_.second_jump());
}

TEST_F(JumpTest, KeepsItsDirectionInTheAir) {
    for (int frame = 0; frame < 300; ++frame) {
        step({.forward = 1.0F});
    }
    const auto speed = walker_.metres_per_second();
    const auto x = walker_.room().x();
    step({.jump = {.jumps = true}});
    for (int frame = 0; walker_.metres_up() > 0.0F; ++frame) {
        // They look to the left and let go.
        walker_.step({}, {0, 0, 0.02F * static_cast<float>(frame)}, kFrameSeconds);
        if (walker_.metres_up() > 0.0F) {
            EXPECT_NEAR(walker_.metres_per_second(), speed, 1e-3F);
        }
    }
    EXPECT_NEAR(walker_.room().x(), x, 0.01F);
}

/// A slope that goes up towards -z.
class Hillside : public IGround<Hillside> {
private:
    friend IGround<Hillside>;

    [[nodiscard]] GroundPoint do_at(float, float z) const {
        return {.height = -0.3F * z, .rise_z = -0.3F};
    }
    [[nodiscard]] float do_sea_level() const { return -1000.0F; }
};

TEST(JumpOnASlopeTest, EndsOnTheGroundUphillAndDownhill) {
    for (const auto forward : {1.0F, -1.0F}) {
        const Hillside hill;
        Walker walker{hill};
        for (int frame = 0; frame < 300; ++frame) {
            walker.step({.forward = forward}, kInRoom, kFrameSeconds);
        }
        walker.step({.forward = forward, .jump = {.jumps = true}}, kInRoom, kFrameSeconds);
        auto seconds = kFrameSeconds;
        while (walker.metres_up() > 0.0F) {
            walker.step({.forward = forward}, kInRoom, kFrameSeconds);
            seconds += kFrameSeconds;
        }
        EXPECT_EQ(seconds < JumpArc::seconds(1.0F), forward > 0.0F);
        EXPECT_NEAR(walker.room().height(), -0.3F * walker.room().z(), 0.1F);
    }
}

/// The player really hops, so their eyes go up twice: with the headset and with the
/// avatar. Only the higher of the two may show.
TEST_F(JumpTest, ARealHopIsNotCountedTwice) {
    JumpControls controls{true, true};
    const auto body = BodyMoves{kStanding}.hold(2).hop(0.25F).hold(1);
    auto seconds = 100.0;
    auto highest = 0.0F;
    auto last = kStanding;
    for (const auto height : body.measured()) {
        seconds += BodyMoves::kFrameSeconds;
        const BodyHeights heights{.neck_seconds = seconds, .neck = height};
        step({.jump = controls.read(heights, false)});
        const auto seen = walker_.room().height() + height;
        EXPECT_LT(std::abs(seen - last), 0.06F) << "no leap from one frame to the next";
        last = seen;
        highest = std::max(highest, seen);
    }
    EXPECT_NEAR(highest, kStanding + 0.06F + JumpArc::height(1.0F), 0.12F);
    EXPECT_NEAR(last, kStanding, 0.01F);
}

TEST(JumpControlsTest, EachWayCanBeSwitchedOff) {
    const auto body = BodyMoves{kStanding}.hold(2).hop(0.25F).hold(1).measured();
    auto hands = BodyMoves{0.8F}.hold(2).move_to(1.5F, 0.3F).hold(2).measured();
    const auto jumps = [&](bool by_hopping, bool by_swinging, bool hops) {
        JumpControls controls{by_hopping, by_swinging};
        auto seconds = 100.0;
        int count = 0;
        for (std::size_t i = 0; i < std::min(body.size(), hands.size()); ++i) {
            seconds += BodyMoves::kFrameSeconds;
            const BodyHeights heights{seconds, hops ? body[i] : kStanding, seconds, hands[i], hands[i]};
            count += controls.read(heights, false).jumps ? 1 : 0;
        }
        return count;
    };
    EXPECT_EQ(jumps(true, false, true), 1);
    EXPECT_EQ(jumps(true, false, false), 0);
    EXPECT_EQ(jumps(false, true, false), 1);
    EXPECT_EQ(jumps(false, false, true), 0);
}

}  // namespace
}  // namespace vw::client
