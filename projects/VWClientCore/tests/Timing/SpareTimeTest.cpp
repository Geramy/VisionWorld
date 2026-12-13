#include <VWClientCore/Timing/SpareTime.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

class SpareTimeTest : public testing::Test {
protected:
    /// Pictures that need `milliseconds`, and `details` more while there is time for them.
    /// Says how often that changed.
    int draw(double milliseconds, double seconds, double details = 0.0, double hertz = 90.0) {
        int changes = 0;
        for (int frame = 0; frame < static_cast<int>(seconds * hertz); ++frame) {
            const bool was_short = time_.is_short();
            time_.add_gpu((milliseconds + (was_short ? 0.0 : details)) / 1000.0);
            time_.add_frame(now_ += 1.0 / hertz);
            changes += was_short != time_.is_short() ? 1 : 0;
        }
        return changes;
    }

    SpareTime time_;
    double now_ = 100.0;
};

TEST_F(SpareTimeTest, TodaysPicturesLeaveTimeForDetails) {
    EXPECT_EQ(draw(8.7, 60.0), 0);
    EXPECT_FALSE(time_.is_short());
}

TEST_F(SpareTimeTest, RunsShortWithinTwoSeconds) {
    draw(8.0, 10.0);
    draw(10.8, 2.0);
    EXPECT_TRUE(time_.is_short());
}

TEST_F(SpareTimeTest, TheDetailsComeBackAfterACalm) {
    draw(10.8, 5.0);
    draw(8.0, 4.0);
    EXPECT_TRUE(time_.is_short());
    draw(8.0, 4.0);
    EXPECT_FALSE(time_.is_short());
}

TEST_F(SpareTimeTest, DetailsThatAreTooMuchAreTriedLessAndLessOften) {
    EXPECT_LE(draw(9.0, 1800.0, 2.0), 24);
}

TEST_F(SpareTimeTest, ASlowPictureNowAndThenIsNoReason) {
    for (int second = 0; second < 60; ++second) {
        time_.add_gpu(0.030);
        EXPECT_EQ(draw(8.0, 1.0), 0);
    }
}

TEST_F(SpareTimeTest, AFasterHeadsetHasLessTime) {
    draw(8.0, 10.0, 0.0, 120.0);
    EXPECT_TRUE(time_.is_short());
}

/// As measured on the headset with 20 others: half of the pictures take 8.5 ms, one in twenty 9.4.
TEST_F(SpareTimeTest, TheDetailsComeBackAlsoWhenPicturesDiffer) {
    draw(10.8, 5.0);
    EXPECT_TRUE(time_.is_short());
    for (int round = 0; round < 90; ++round) {
        draw(8.5, 0.1);
        draw(9.4, 0.02);
    }
    EXPECT_FALSE(time_.is_short());
}

TEST_F(SpareTimeTest, APauseIsNoCalm) {
    draw(10.8, 5.0);
    now_ += 600.0;
    draw(8.0, 1.0);
    EXPECT_TRUE(time_.is_short());
}

}  // namespace
}  // namespace vw::client
