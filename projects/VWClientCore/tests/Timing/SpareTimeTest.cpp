#include <VWClientCore/Timing/SpareTime.hpp>

#include <gtest/gtest.h>

#include <random>

namespace vw::client {
namespace {

class SpareTimeTest : public testing::Test {
protected:
    /// Pictures of which so many of 100 are late, and `details` more while there is time for them.
    /// Late ones come at random moments, the same in every run. Says how often that changed.
    int draw(double late, double seconds, double details = 0.0, double gpu_milliseconds = 9.7) {
        int changes = 0;
        for (int frame = 0; frame < static_cast<int>(seconds * kHertz); ++frame) {
            const bool was_short = time_.is_short();
            const bool is_late = chance_(random_) < late + (was_short ? 0.0 : details);
            time_.add_picture(gpu_milliseconds / 1000.0, is_late ? -0.0004 : 0.0011);
            time_.add_frame(now_ += 1.0 / kHertz);
            changes += was_short != time_.is_short() ? 1 : 0;
        }
        return changes;
    }

    static constexpr double kHertz = 90.0;
    SpareTime time_;
    double now_ = 100.0;
    std::mt19937 random_{7};
    std::uniform_real_distribution<double> chance_{0.0, 100.0};
};

/// A visit on a headset with 20 others: the chip worked 9.5 to 9.9 ms on a picture. When that
/// counted, the details were away from second 58 to 79, and from 83 to the end at 338.
TEST_F(SpareTimeTest, AVisitWithABusyChipAndFewLatePicturesKeepsTheDetails) {
    struct Part {
        double seconds, late, gpu_milliseconds;
    };
    for (const auto& part : {Part{20, 7.1, 9.6}, Part{60, 4.6, 9.5}, Part{60, 3.8, 9.7}, Part{60, 5.0, 9.8},
                             Part{60, 2.7, 9.9}, Part{51, 0.6, 9.8}}) {
        EXPECT_EQ(draw(part.late, part.seconds, 0.0, part.gpu_milliseconds), 0);
    }
    EXPECT_FALSE(time_.is_short());
}

TEST_F(SpareTimeTest, RunsShortWithinTwoSeconds) {
    draw(3.0, 10.0);
    draw(45.0, 2.0);
    EXPECT_TRUE(time_.is_short());
}

TEST_F(SpareTimeTest, TheDetailsComeBackAfterACalm) {
    draw(45.0, 5.0);
    draw(1.0, 4.0);
    EXPECT_TRUE(time_.is_short());
    draw(1.0, 5.0);
    EXPECT_FALSE(time_.is_short());
}

TEST_F(SpareTimeTest, DetailsThatAreTooMuchAreTriedLessAndLessOften) {
    EXPECT_LE(draw(3.0, 1800.0, 30.0), 24);
}

TEST_F(SpareTimeTest, AFewLatePicturesNowAndThenAreNoReason) {
    for (int second = 0; second < 60; ++second) {
        for (int late = 0; late < 4; ++late) {
            time_.add_picture(0.011, -0.002);
        }
        EXPECT_EQ(draw(0.0, 1.0), 0);
    }
}

/// Then the processor began too late, and plainer pictures would not help.
TEST_F(SpareTimeTest, LatePicturesWithLittleWorkForTheChipAreNoReason) {
    EXPECT_EQ(draw(60.0, 30.0, 0.0, 4.0), 0);
    EXPECT_FALSE(time_.is_short());
}

TEST_F(SpareTimeTest, TheDetailsComeBackAlsoWhenSomePicturesAreLate) {
    draw(45.0, 5.0);
    EXPECT_TRUE(time_.is_short());
    draw(5.0, 60.0);
    EXPECT_FALSE(time_.is_short());
}

TEST_F(SpareTimeTest, APauseIsNoCalm) {
    draw(45.0, 5.0);
    now_ += 600.0;
    draw(1.0, 1.0);
    EXPECT_TRUE(time_.is_short());
}

}  // namespace
}  // namespace vw::client
