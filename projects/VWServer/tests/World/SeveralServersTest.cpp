#include "TwoInAWorld.hpp"

#include <VWServer/World/WorldServer.hpp>

#include <chrono>
#include <cstdint>
#include <set>

namespace vw::server {
namespace {

using namespace std::chrono_literals;

/// One of several servers that run the same world, with two visitors.
class OneServer {
public:
    explicit OneServer(const WorldRules& rules) : world_(transport_, rules) {
        for (auto* const headset : {&first_, &second_}) {
            headset->send(packets::VWHelloPacket{kProtocolVersion, "Somebody"});
        }
    }

    void step(TimePoint now) {
        world_.step(now);
        first_.receive();
        second_.receive();
    }

    [[nodiscard]] std::uint32_t tick() const { return world_.tick(); }
    [[nodiscard]] std::set<PlayerId> players() const { return {first_.player, second_.player}; }

private:
    net::LoopbackNetwork network_;
    net::LoopbackTransport transport_ = network_.attach(kServer);
    WorldServer<net::LoopbackTransport> world_;
    TestHeadset first_{network_, PeerId{1}};
    TestHeadset second_{network_, PeerId{2}};
};

TEST(SeveralServersTest, GiveNobodyTheSameIdAndHaveTheSameTime) {
    constexpr std::uint16_t kLastNumber = 0xFFFF;
    const TimePoint began{5s};
    WorldRules rules;
    rules.began_at = began;
    OneServer main{rules};
    // Each runs the land where its people start.
    rules.server_number = 1;
    rules.servers = ServerMap{{{rules.spawn, 1'000.0F, 1}}};
    OneServer helper{rules};
    rules.server_number = kLastNumber;
    rules.servers = ServerMap{{{rules.spawn, 1'000.0F, kLastNumber}}};
    OneServer last{rules};

    // The helper starts an hour later, and is never asked at the same moment.
    main.step(began);
    auto now = began + 1h;
    for (auto i = 0; i < 20; ++i, now += 33ms) {
        main.step(now);
        helper.step(now + 7ms);
        last.step(now + 14ms);
        EXPECT_LE(helper.tick() - main.tick(), 1U);
        EXPECT_LE(last.tick() - main.tick(), 1U);
    }

    std::set<PlayerId> everybody;
    for (const auto* const server : {&main, &helper, &last}) {
        everybody.merge(server->players());
    }
    EXPECT_EQ(everybody.size(), 6U);
    EXPECT_FALSE(everybody.contains(PlayerId{})) << "that is nobody";
}

/// Ada in a world that has given land away which begins 20 m from where she starts.
class LandOfAnotherTest : public TwoInAWorld {
protected:
    static WorldRules rules() {
        WorldRules rules;
        rules.checks_height = false;
        rules.servers = ServerMap{{{moved_by(rules.spawn, {1'000.0F, 0, 0}), 980.0F, 1}}};
        return rules;
    }

    LandOfAnotherTest() : TwoInAWorld(rules()) {}
};

TEST_F(LandOfAnotherTest, LetsNobodyWalkOnIt) {
    join_both();
    const auto walk_to = [&](std::uint32_t sequence, float metres) {
        ada_.send(move(sequence, metres));
        step(1s);
        step();
    };
    const auto metres = [&] {
        return offset_between(rules_.spawn, ada_.avatars.at(ada_.player).position()).x();
    };
    walk_to(1, 19.0F);
    EXPECT_NEAR(metres(), 19.0F, 0.001F);
    walk_to(2, 21.0F);
    EXPECT_NEAR(metres(), 19.0F, 0.001F);
    walk_to(3, 18.0F);
    EXPECT_NEAR(metres(), 18.0F, 0.001F);
}

TEST_F(LandOfAnotherTest, LetsNobodyTravelThere) {
    join_both();
    const auto place = moved_by(rules_.spawn, {1'000.0F, 0, 0});
    work_out_land(place);
    ada_.send(packets::VWTravelRequestPacket::to_place(1, 0, place));
    step();
    step();
    EXPECT_EQ(ada_.travel, packets::TravelResult::NotAllowed);
}

TEST(SeveralServersTest, LetNobodyInWhereTheStartIsNotTheirs) {
    net::LoopbackNetwork network;
    auto transport = network.attach(kServer);
    WorldRules rules;
    rules.server_number = 1;
    WorldServer<net::LoopbackTransport> helper{transport, rules};
    TestHeadset ada{network, PeerId{1}};
    ada.send(packets::VWHelloPacket{kProtocolVersion, "Ada"});
    helper.step(TimePoint{});
    EXPECT_EQ(helper.player_count(), 0U);
}

}  // namespace
}  // namespace vw::server
