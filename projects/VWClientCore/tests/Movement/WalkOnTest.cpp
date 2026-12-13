#include <VWClientCore/Movement/WalkOn.hpp>

#include <VWClientCore/Movement/PinchControls.hpp>

#include <gtest/gtest.h>

#include <cmath>

namespace vw::client {
namespace {

constexpr float kFrameSeconds = 1.0F / 90.0F;
constexpr float kFast = 0.5F;

class WalkOnTest : public testing::Test {
protected:
    WalkInput pinch(float forward, float onward = 0.0F) {
        return walk_on_.update({.forward = forward}, true, onward, kFrameSeconds);
    }
    WalkInput let_go(float seconds = kFrameSeconds) {
        WalkInput input;
        for (auto passed = 0.0F; passed < seconds - kFrameSeconds / 2; passed += kFrameSeconds) {
            input = walk_on_.update({}, false, 0.0F, kFrameSeconds);
        }
        return input;
    }

    WalkOn walk_on_;
};

TEST_F(WalkOnTest, AHandAtRestStopsWhenItLetsGo) {
    static_cast<void>(pinch(1.0F));
    EXPECT_FLOAT_EQ(let_go().forward, 0.0F);
    static_cast<void>(pinch(1.0F, WalkOn::kFlickMetresPerSecond / 2));
    EXPECT_FLOAT_EQ(let_go().forward, 0.0F);
    EXPECT_FALSE(walk_on_.is_on());
}

TEST_F(WalkOnTest, AFlickWalksOnAsFastAsBefore) {
    static_cast<void>(pinch(0.8F, kFast));
    EXPECT_FLOAT_EQ(let_go(60.0F).forward, 0.8F);
    EXPECT_TRUE(walk_on_.is_on());
}

TEST_F(WalkOnTest, AFlickNeitherCrawlsNorRuns) {
    static_cast<void>(pinch(0.1F, kFast));
    EXPECT_FLOAT_EQ(let_go().forward, WalkOn::kSlowest);
    static_cast<void>(walk_on_.update({.forward = 1.0F, .run = 1.0F}, true, kFast, kFrameSeconds));
    const auto input = let_go();
    EXPECT_FLOAT_EQ(input.forward, 1.0F);
    EXPECT_FLOAT_EQ(input.run, 0.0F);
}

TEST_F(WalkOnTest, AFlickThatNeverWalkedDoesNothing) {
    static_cast<void>(pinch(0.0F, kFast));
    EXPECT_FLOAT_EQ(let_go().forward, 0.0F);
}

TEST_F(WalkOnTest, TheNextPinchStopsSoftly) {
    static_cast<void>(pinch(1.0F, kFast));
    static_cast<void>(let_go(2.0F));
    auto last = pinch(0.0F).forward;
    EXPECT_GT(last, 0.95F);
    for (int frame = 0; frame < 60; ++frame) {
        const auto now = pinch(0.0F).forward;
        EXPECT_LE(now, last);
        EXPECT_LT(last - now, 0.04F);
        last = now;
    }
    EXPECT_FLOAT_EQ(last, 0.0F);
    EXPECT_FLOAT_EQ(let_go().forward, 0.0F);
}

TEST_F(WalkOnTest, TheNextPinchTakesOverWhenItPushes) {
    static_cast<void>(pinch(0.6F, kFast));
    static_cast<void>(let_go(1.0F));
    EXPECT_FLOAT_EQ(pinch(0.9F).forward, 0.9F);
    EXPECT_FLOAT_EQ(pinch(-1.0F).forward, -1.0F);
}

TEST_F(WalkOnTest, StopsWhenToldTo) {
    static_cast<void>(pinch(1.0F, kFast));
    static_cast<void>(let_go());
    walk_on_.stop();
    EXPECT_GT(let_go().forward, 0.5F);
    EXPECT_FLOAT_EQ(let_go(1.0F).forward, 0.0F);

    static_cast<void>(pinch(1.0F, kFast));
    static_cast<void>(let_go());
    walk_on_.forget();
    EXPECT_FLOAT_EQ(let_go().forward, 0.0F);
}

TEST_F(WalkOnTest, StopsWhereTheWayIsBlocked) {
    static_cast<void>(pinch(1.0F, kFast));
    static_cast<void>(let_go());
    const auto go = [&](float metres_per_second) {
        for (int frame = 0; frame < 60; ++frame) {
            walk_on_.notice_speed(metres_per_second, kFrameSeconds);
        }
    };
    go(1.4F);
    EXPECT_TRUE(walk_on_.is_on());
    go(0.0F);
    EXPECT_FALSE(walk_on_.is_on());
}

/// How fast the hand seems to go at the end of a push of 4 cm, and after resting there.
TEST(WalkOnWithHandsTest, TellsAFlickFromARest) {
    for (const auto frames_per_report : {1, 3}) {
        for (const auto metres_per_second : {0.1F, 0.4F, 0.8F}) {
            PinchControls controls;
            const auto read = [&](float metres) {
                static_cast<void>(
                    controls.read(Pinch{1, 0, metres, 0}, {{}, 1.4F}, kFrameSeconds));
            };
            read(0.0F);
            auto reported = 0.0F;
            const auto frames = static_cast<int>(0.04F / metres_per_second / kFrameSeconds);
            for (int frame = 1; frame <= frames; ++frame) {
                if (frame % frames_per_report == 0) {
                    reported = static_cast<float>(frame) * metres_per_second * kFrameSeconds;
                }
                read(reported);
            }
            const bool is_flick = controls.onward() > WalkOn::kFlickMetresPerSecond;
            EXPECT_EQ(is_flick, metres_per_second > WalkOn::kFlickMetresPerSecond)
                << metres_per_second << " m/s, " << controls.onward();
            for (int frame = 0; frame < 18; ++frame) {
                read(reported);
            }
            EXPECT_LT(controls.onward(), WalkOn::kFlickMetresPerSecond);
        }
    }
}

}  // namespace
}  // namespace vw::client
