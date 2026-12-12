#include <VWBot/Crowd/Bot.hpp>

#include <VWServer/World/WorldServer.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>

#include <gtest/gtest.h>

#include <list>

namespace vw::bot {
namespace {

constexpr PeerId kServer{1000};

/// Bots and the real server in one process, on a clock the test controls.
class BotTest : public testing::Test {
protected:
    void add(const std::string& behaviour) {
        const auto number = static_cast<std::uint32_t>(bots_.size() + 1);
        bots_.emplace_back(network_.attach(PeerId{number}), kServer, behaviour,
                           AnyBehaviour::named(behaviour, number), now_);
    }

    void run_for(std::chrono::seconds time) {
        constexpr auto kStep = std::chrono::milliseconds{33};
        for (const auto ends_at = now_ + time; now_ < ends_at; now_ += kStep) {
            world_.step(now_);
            for (auto& bot : bots_) {
                bot.step(now_);
            }
        }
    }

    net::LoopbackNetwork network_;
    net::LoopbackTransport transport_ = network_.attach(kServer);
    server::WorldServer<net::LoopbackTransport> world_{transport_, {}};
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

}  // namespace
}  // namespace vw::bot
