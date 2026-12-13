#include <VWBot/Crowd/BotReport.hpp>

#include <gtest/gtest.h>

namespace vw::bot {
namespace {

BotReport good() {
    return {"Bot", false, true, 10.0, 30, 300, 0, 4};
}

TEST(BotReportTest, FindsEachKindOfTrouble) {
    EXPECT_FALSE(good().problem(4));

    auto refused = good();
    refused.joined = false;
    EXPECT_TRUE(refused.problem(4));

    auto jerky = good();
    jerky.updates = 200;
    EXPECT_TRUE(jerky.problem(4));
    jerky.min_update_share = 0.6;
    EXPECT_FALSE(jerky.problem(4)) << "enough on a bad link";

    auto alone = good();
    alone.most_others_seen = 3;
    EXPECT_TRUE(alone.problem(4));

    auto pushed = good();
    pushed.corrections = 1;
    EXPECT_TRUE(pushed.problem(4));

    auto falling = good();
    falling.land.steps_without_ground = 1;
    EXPECT_TRUE(falling.problem(4));

    auto dreaming = good();
    dreaming.sky_metres_apart = 5.0;
    EXPECT_TRUE(dreaming.problem(4));

    auto cheater = good();
    cheater.breaks_rules = true;
    EXPECT_TRUE(cheater.problem(4));
    cheater.corrections = 1;
    EXPECT_FALSE(cheater.problem(4));
}

}  // namespace
}  // namespace vw::bot
