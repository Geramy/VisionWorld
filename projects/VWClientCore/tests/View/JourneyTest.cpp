#include <VWClientCore/View/Journey.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

constexpr float kFrame = 1.0F / 90.0F;

class JourneyTest : public testing::Test {
protected:
    /// How often everything had to change.
    int pass(float seconds, std::uint32_t visit, bool is_asking, bool has_land) {
        int changes = 0;
        for (auto now = 0.0F; now < seconds; now += kFrame) {
            if (journey_.advance(visit, is_asking, has_land, kFrame)) {
                EXPECT_FLOAT_EQ(journey_.darkness(), 1.0F);
                ++changes;
            }
        }
        return changes;
    }

    Journey journey_;
};

TEST_F(JourneyTest, BeginsInTheDarkUntilThereIsLand) {
    EXPECT_EQ(pass(1.0F, 0, false, false), 0);
    EXPECT_FLOAT_EQ(journey_.darkness(), 1.0F);
    EXPECT_TRUE(journey_.is_under_way());
    EXPECT_EQ(pass(1.0F, 0, false, true), 0);
    EXPECT_FLOAT_EQ(journey_.darkness(), 0.0F);
    EXPECT_FALSE(journey_.is_under_way());
}

TEST_F(JourneyTest, GoesStraightToAServerThatAnswersFirst) {
    EXPECT_EQ(pass(kFrame, 1, false, false), 1);
    EXPECT_EQ(pass(1.0F, 1, false, true), 0);
    EXPECT_FLOAT_EQ(journey_.darkness(), 0.0F);
}

TEST_F(JourneyTest, LeavesTheAppsOwnLandInTheDark) {
    pass(1.0F, 0, false, true);
    EXPECT_EQ(pass(1.0F, 1, false, false), 1);
    EXPECT_FLOAT_EQ(journey_.darkness(), 1.0F);
}

TEST_F(JourneyTest, ChangesEverythingOnceInTheDark) {
    pass(1.0F, 1, false, true);
    EXPECT_EQ(pass(0.1F, 1, true, true), 0);
    EXPECT_GT(journey_.darkness(), 0.0F);
    EXPECT_EQ(pass(2.0F, 2, false, false), 1);
    EXPECT_FLOAT_EQ(journey_.darkness(), 1.0F);
    EXPECT_TRUE(journey_.is_under_way());
    EXPECT_EQ(pass(2.0F, 2, false, true), 0);
    EXPECT_FLOAT_EQ(journey_.darkness(), 0.0F);
    EXPECT_FALSE(journey_.is_under_way());
}

TEST_F(JourneyTest, StaysWhenTheServerSaysNo) {
    pass(1.0F, 1, false, true);
    EXPECT_EQ(pass(0.3F, 1, true, true), 0);
    EXPECT_EQ(pass(2.0F, 1, false, true), 0);
    EXPECT_FLOAT_EQ(journey_.darkness(), 0.0F);
}

TEST_F(JourneyTest, DoesNotWaitForeverForLand) {
    pass(1.0F, 1, false, true);
    EXPECT_EQ(pass(20.0F, 2, false, false), 1);
    EXPECT_FLOAT_EQ(journey_.darkness(), 0.0F);
}

}  // namespace
}  // namespace vw::client
