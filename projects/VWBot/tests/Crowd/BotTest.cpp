#include <VWBot/Crowd/Bot.hpp>
#include <VWBot/Weather/SkyCheck.hpp>

#include <VWServer/World/WorldServer.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <list>

namespace vw::bot {
namespace {

constexpr PeerId kServer{1000};

/// Bots and the real server in one process, on a clock the test controls.
class BotTest : public testing::Test {
protected:
    void add(const std::string& behaviour, HandActor hands = HandActor{}) {
        const auto number = static_cast<std::uint32_t>(bots_.size() + 1);
        bots_.emplace_back(network_.attach(PeerId{number}), kServer, behaviour,
                           AnyBehaviour::named(behaviour, number), now_, FriendMaker{}, SmallTalk{},
                           std::move(hands));
    }

    void run_for(std::chrono::milliseconds time) {
        constexpr auto kStep = std::chrono::milliseconds{33};
        for (const auto ends_at = now_ + time; now_ < ends_at; now_ += kStep) {
            world_.land().generator().finish();
            world_.step(now_);
            for (auto& bot : bots_) {
                bot.step(now_);
            }
        }
    }

    net::LoopbackNetwork network_;
    net::LoopbackTransport transport_ = network_.attach(kServer);
    server::WorldServer<net::LoopbackTransport> world_{transport_, {.checks_height = true}};
    std::list<Bot<net::LoopbackTransport>> bots_;
    TimePoint now_{};
};

TEST_F(BotTest, AnHonestCrowdHasNothingToReport) {
    for (const auto* behaviour : {"stand", "wander", "circle"}) {
        add(behaviour);
    }
    run_for(std::chrono::seconds{20});
    for (const auto& bot : bots_) {
        const auto problem = bot.report().problem(2);
        EXPECT_FALSE(problem) << bot.report().name << " " << problem.value_or("");
    }
}

TEST_F(BotTest, TravellersGetTheServersLandAndStandOnIt) {
    for (int i = 0; i < 3; ++i) {
        add("travel");
    }
    run_for(std::chrono::seconds{45});
    for (const auto& bot : bots_) {
        const auto report = bot.report();
        EXPECT_FALSE(report.problem(0)) << report.problem(0).value_or("");
        EXPECT_GT(length(vw::offset_between(server::WorldRules{}.spawn, bot.client().own()->position())),
                  600.0F)
            << "it must leave all the land it got at first";

        const auto& place = bot.client().own()->position();
        EXPECT_NEAR(place.local().y(), standing_height(world_.land().height_at(place), world_.land().known_water_at(place)), 0.02F);
        for (const auto& [id, chunk] : bot.client().land()) {
            EXPECT_TRUE(std::ranges::equal(chunk->heights(), world_.land().get(id).chunk()->heights()));
        }
    }
}

TEST_F(BotTest, AllSeeTheSameCloudsWheneverTheyCameAndWhateverTheWind) {
    add("stand");
    run_for(std::chrono::seconds{20});
    add("wander");
    CloudWeather storm;
    storm.layers[0].wind_x = -40.0F;
    storm.layers[1].wind_z = 60.0F;
    world_.weather().turn_to(storm, 5);
    for (int second = 0; second < 20; ++second) {
        run_for(std::chrono::seconds{1});
        const auto first = bots_.front().client().weather_at(now_);
        EXPECT_LT(SkyCheck::metres_apart(first, bots_.back().client().weather_at(now_)),
                  SkyCheck::kMaxMetresApart);
        EXPECT_LT(SkyCheck::metres_apart(first, world_.weather().at(world_.tick())), 4.0);
    }
    EXPECT_FLOAT_EQ(bots_.back().client().weather_at(now_)->layers[0].wind_x, -40.0F);
}

TEST_F(BotTest, TheServerKeepsMovingACheaterBack) {
    add("teleport");
    add("stand");
    run_for(std::chrono::seconds{10});
    EXPECT_GE(bots_.front().report().corrections, 2U);
    EXPECT_FALSE(bots_.front().report().problem(1));

    const auto& seen = bots_.back().client().others().in_view();
    ASSERT_EQ(seen.size(), 1U);
    const server::WorldRules rules;
    EXPECT_LT(length(vw::offset_between(rules.spawn, seen.begin()->second.position())),
              TeleportBehaviour::kJumpMetres / 2);
}

TEST_F(BotTest, OthersSeeAJumpAndTheServerAllowsIt) {
    add("jump");
    add("stand");
    auto highest = 0.0F;
    for (int i = 0; i < 300; ++i) {
        run_for(std::chrono::milliseconds{33});
        for (const auto& [player, avatar] : bots_.back().client().others().in_view()) {
            highest = std::max(highest, avatar.position().local().y() -
                                            world_.land().height_at(avatar.position()));
        }
    }
    EXPECT_NEAR(highest, JumpArc::height(1.0F), 0.1F);
    EXPECT_EQ(bots_.front().report().corrections, 0U);
}

TEST_F(BotTest, OthersSeeWhoWavesWithoutMovingTheirFeet) {
    add("stand", HandActor::named("wave", 1));
    add("stand");
    auto waves = 0;
    auto poses = std::size_t{0};
    for (int i = 0; i < 300; ++i) {
        run_for(std::chrono::milliseconds{33});
        for (const auto& pose : bots_.back().client().others().recent_poses()) {
            ++poses;
            const auto& hand = pose.body.left ? pose.body.left : pose.body.right;
            waves += hand && hand->wrist.y > 1.4F ? 1 : 0;
        }
    }
    EXPECT_GT(waves, 100);
    EXPECT_GT(poses, 100U);
    EXPECT_TRUE(bots_.front().client().others().recent_poses().empty());
    EXPECT_EQ(bots_.front().report().corrections, 0U);
    EXPECT_LT(length(vw::offset_between(server::WorldRules{}.spawn, bots_.front().client().own()->position())), 30.0F);
}

TEST_F(BotTest, CloudsStayTogetherWhenTheServerStoodStillForAMoment) {
    add("stand");
    run_for(std::chrono::seconds{10});
    for (int i = 0; i < 5; ++i) {
        now_ += std::chrono::milliseconds{400};
        run_for(std::chrono::seconds{1});
    }
    add("stand");
    run_for(std::chrono::seconds{2});
    const auto apart = SkyCheck::metres_apart(bots_.front().client().weather_at(now_),
                                              bots_.back().client().weather_at(now_));
    EXPECT_LT(apart, 1.0);
}

}  // namespace
}  // namespace vw::bot
