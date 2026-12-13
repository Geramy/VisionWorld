#include <VWClientCore/Timing/FrameTally.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

constexpr double kPeriod = 1.0 / 90.0;

TEST(FrameTallyTest, FindsTheRefreshRateAndMissedFrames) {
    FrameTally tally;
    auto shown_at = 1000.0;
    for (int frame = 0; frame < 100; ++frame) {
        // Frame 50 comes two refreshes late.
        shown_at += frame == 50 ? 3 * kPeriod : kPeriod;
        tally.add_frame(shown_at, 0.002);
    }
    EXPECT_EQ(tally.frame_count(), 100U);
    EXPECT_DOUBLE_EQ(tally.cpu_seconds(0.95), 0.002);
    EXPECT_NEAR(tally.refresh_hz(), 90.0, 0.01);
    EXPECT_EQ(tally.missed_count(), 2U);
    EXPECT_NEAR(tally.longest_gap(), 3.0 / 90.0, 1e-6);

    tally.pause();
    tally.add_frame(shown_at + 30.0, 0.002);
    EXPECT_EQ(tally.missed_count(), 2U);
}

TEST(FrameTallyTest, CountsLateFrames) {
    FrameTally tally;
    tally.add_gpu(0.005, 0.004);
    tally.add_gpu(0.006, 0.0);
    tally.add_gpu(0.012, -0.001);
    EXPECT_EQ(tally.late_count(), 1U);
    EXPECT_EQ(tally.unseen_count(), 0U);
    tally.add_unseen();
    EXPECT_EQ(tally.unseen_count(), 1U);
    EXPECT_DOUBLE_EQ(tally.gpu_seconds(1.0), 0.012);
    EXPECT_DOUBLE_EQ(tally.spare_seconds(0.0), -0.001);
}

TEST(FrameTallyTest, OneSlowFrameShowsOnlyInTheWorst) {
    std::vector<double> values(199, 1.0);
    values.push_back(50.0);
    EXPECT_DOUBLE_EQ(FrameTally::percentile(values, 0.50), 1.0);
    EXPECT_DOUBLE_EQ(FrameTally::percentile(values, 0.99), 1.0);
    EXPECT_DOUBLE_EQ(FrameTally::percentile(values, 1.00), 50.0);
    EXPECT_DOUBLE_EQ(FrameTally::percentile({}, 0.5), 0.0);
}

TEST(FrameTallyTest, HasNothingToSayAboutNothing) {
    const FrameTally tally;
    EXPECT_DOUBLE_EQ(tally.refresh_hz(), 0.0);
    EXPECT_EQ(tally.missed_count(), 0U);
    EXPECT_FALSE(tally.summary().empty());
}

}  // namespace
}  // namespace vw::client
