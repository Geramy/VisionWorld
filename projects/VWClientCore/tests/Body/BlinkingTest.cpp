#include <VWClientCore/Body/Blinking.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

constexpr float kFrameSeconds = 1.0F / 90.0F;

TEST(BlinkingTest, EyesCloseEveryFewSecondsAndOpenAgain) {
    Blinking blinking{5};
    int blinks = 0;
    int shut_frames = 0;
    bool was_closed = false;
    for (int frame = 0; frame < 90 * 60; ++frame) {
        blinking.advance(kFrameSeconds);
        const bool is_closed = blinking.closed() > 0.8F;
        blinks += is_closed && !was_closed ? 1 : 0;
        shut_frames += is_closed ? 1 : 0;
        was_closed = is_closed;
    }
    EXPECT_GE(blinks, 8);
    EXPECT_LE(blinks, 35);
    EXPECT_LT(shut_frames, 90 * 60 / 20);
}

TEST(BlinkingTest, PeopleBlinkAtTheirOwnTimes) {
    Blinking one{5};
    Blinking two{6};
    int together = 0;
    int alone = 0;
    for (int frame = 0; frame < 90 * 60; ++frame) {
        one.advance(kFrameSeconds);
        two.advance(kFrameSeconds);
        const int closed = (one.closed() > 0.0F ? 1 : 0) + (two.closed() > 0.0F ? 1 : 0);
        together += closed == 2 ? 1 : 0;
        alone += closed == 1 ? 1 : 0;
    }
    EXPECT_GT(alone, 4 * together);
}

}  // namespace
}  // namespace vw::client
