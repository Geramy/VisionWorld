#include <VWBot/Crowd/Bot.hpp>

#include <VWServer/World/WorldServer.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Movement/StandingHeight.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <list>
#include <string>
#include <vector>

namespace vw::bot {
namespace {

constexpr PeerId kServer{1000};
constexpr float kAfloat = standing_height(-1'000.0F, kSeaLevelMetres);

/// A world that begins in the sea.
class DivingTest : public testing::Test {
protected:
    void let_in(const std::string& behaviour) {
        const auto number = static_cast<std::uint32_t>(bots_.size() + 1);
        bots_.emplace_back(network_.attach(PeerId{number}), kServer, behaviour,
                           AnyBehaviour::named(behaviour, number), now_, FriendMaker{}, SmallTalk{},
                           HandActor{});
    }

    /// Puts the bottom all around the start this far below the surface.
    void flood(float metres) {
        const auto bottom = static_cast<std::int32_t>(100.0F * (kSeaLevelMetres - metres));
        for (const auto x : {-128.0F, 0.0F, 128.0F}) {
            for (const auto z : {-128.0F, 0.0F, 128.0F}) {
                const auto place = moved_by(server::WorldRules{}.spawn, {x, 0.0F, z});
                world_.land().reshape(TerrainChunkId::containing(place),
                                      std::vector<std::int32_t>(TerrainChunk::kSampleCount, bottom));
            }
        }
    }

    /// The lowest place that the second bot sees the first one at, after some seconds.
    float lowest_seen_in(int seconds) {
        auto lowest = 0.0F;
        for (auto step = 0; step < seconds * 30; ++step) {
            now_ += std::chrono::milliseconds{33};
            world_.land().generator().finish();
            world_.step(now_);
            std::ranges::for_each(bots_, [&](auto& bot) { bot.step(now_); });
            if (step > 5 * 30) {
                for (const auto& [player, avatar] : bots_.back().client().others().in_view()) {
                    lowest = std::min(lowest, height_of(avatar.position()));
                }
            }
        }
        return lowest;
    }

    net::LoopbackNetwork network_;
    net::LoopbackTransport transport_ = network_.attach(kServer);
    server::WorldServer<net::LoopbackTransport> world_{transport_, {.checks_height = true}};
    std::list<Bot<net::LoopbackTransport>> bots_;
    TimePoint now_{};
};

TEST_F(DivingTest, OthersSeeADiverAndTheServerAllowsIt) {
    flood(12.0F);
    let_in("dive");
    let_in("stand");
    EXPECT_NEAR(lowest_seen_in(40), kAfloat - DiveBehaviour::kDeepestMetres, 0.1F);
    EXPECT_NEAR(height_of(bots_.back().client().own()->position()), kAfloat, 0.02F);
    for (const auto& bot : bots_) {
        EXPECT_EQ(bot.report().corrections, 0U) << bot.report().name;
    }
}

TEST_F(DivingTest, NobodyGoesThroughTheBottom) {
    flood(3.0F);
    let_in("dive");
    let_in("stand");
    EXPECT_NEAR(lowest_seen_in(40), kSeaLevelMetres - 3.0F, 0.1F);
    EXPECT_EQ(bots_.front().report().corrections, 0U);
}

}  // namespace
}  // namespace vw::bot
