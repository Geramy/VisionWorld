#include <VWBot/Crowd/HandActor.hpp>

#include <gtest/gtest.h>

#include <stdexcept>

namespace vw::bot {
namespace {

TEST(HandActorTest, WavesSoThatOthersSeeIt) {
    auto actor = HandActor::named("wave", 3);
    auto told = 0;
    auto has_raised_a_hand = false;
    for (int step = 0; step < 60; ++step) {
        static_cast<void>(actor.step(0.0F, false, 1.0F / 30.0F));
        if (const auto* body = actor.news(step / 30.0)) {
            ++told;
            for (const auto& hand : {body->left, body->right}) {
                has_raised_a_hand |= hand && hand->wrist.y > 1.4F;
            }
        }
    }
    EXPECT_TRUE(has_raised_a_hand);
    EXPECT_GE(told, 18);
    EXPECT_LE(told, 21);
}

TEST(HandActorTest, HeadMovesWithoutTheFeetAndComesBack) {
    auto actor = HandActor::named("mixed", 5);
    auto way = 0.0F;
    auto farthest = 0.0F;
    for (int step = 0; step < 30 * 300; ++step) {
        // They look to the west.
        way += actor.step(1.5708F, false, 1.0F / 30.0F).x();
        farthest = std::min(farthest, way);
    }
    EXPECT_LT(farthest, -0.2F);
    EXPECT_GT(farthest, -0.6F);
    for (int step = 0; step < 30 * 20; ++step) {
        way += actor.step(1.5708F, true, 1.0F / 30.0F).x();
    }
    EXPECT_NEAR(way, 0.0F, 0.05F);
}

TEST(HandActorTest, ShowsNothingWhenOff) {
    auto actor = HandActor::named("off", 1);
    EXPECT_FLOAT_EQ(actor.step(0.0F, false, 1.0F).x(), 0.0F);
    EXPECT_EQ(actor.news(1.0), nullptr);
    EXPECT_THROW(static_cast<void>(HandActor::named("juggle", 1)), std::invalid_argument);
}

}  // namespace
}  // namespace vw::bot
