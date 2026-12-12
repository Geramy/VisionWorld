#include <VWServer/World/WorldServer.hpp>

#include <VWShared/Net/LoopbackNetwork.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <list>
#include <string>

namespace vw::server {
namespace {

using namespace std::chrono_literals;

constexpr PeerId kServer{1'000'000};

/// Many who join and leave as fast as they can, and one who just stands there.
class ChurnTest : public testing::Test {
protected:
    ChurnTest() { victim_.send(kServer, packets::VWHelloPacket{kProtocolVersion, "Ada"}); }

    void step() {
        now_ += 33ms;
        world_.step(now_);
        victim_.poll([&](PeerId, packets::Channel channel, ByteView frame) {
            packets::ClientDispatcher::dispatch(channel, frame, [&]<typename Packet>(const Packet&) {
                if constexpr (std::same_as<Packet, packets::VWPlayerJoinedPacket> ||
                              std::same_as<Packet, packets::VWPlayerLeftPacket>) {
                    ++news_;
                    news_bytes_ += frame.size();
                }
            });
        });
    }

    net::LoopbackTransport& attacker(std::string origin = {}) {
        return attackers_.emplace_back(network_.attach(PeerId{++last_peer_}, std::move(origin)));
    }

    static void hello(net::LoopbackTransport& from) {
        from.send(kServer, packets::VWHelloPacket{kProtocolVersion, std::string(64, 'x')});
    }
    static void leave(net::LoopbackTransport& from) {
        from.send(kServer, packets::VWLeavePacket{});
    }

    net::LoopbackNetwork network_;
    net::LoopbackTransport transport_ = network_.attach(kServer);
    WorldServer<net::LoopbackTransport> world_{transport_, {}};
    net::LoopbackTransport victim_ = network_.attach(PeerId{1});
    std::list<net::LoopbackTransport> attackers_;
    std::uint64_t last_peer_ = 1;
    TimePoint now_{};
    std::size_t news_ = 0;
    std::size_t news_bytes_ = 0;
};

TEST_F(ChurnTest, AConnectionIsGoodForOneVisit) {
    auto& visitor = attacker();
    for (int i = 0; i < 1000; ++i) {
        hello(visitor);
        leave(visitor);
    }
    hello(visitor);
    step();
    EXPECT_EQ(world_.player_count(), 1U);
    hello(visitor);
    step();
    EXPECT_EQ(world_.player_count(), 1U);
    EXPECT_EQ(news_, 0U) << "it came and went between two turns";
}

TEST_F(ChurnTest, NewsStaysWithinItsLimitHoweverManyComeAndGo) {
    constexpr auto kTicks = 90U;
    for (auto tick = 0U; tick < kTicks; ++tick) {
        for (int i = 0; i < 50; ++i) {
            hello(attacker());
        }
        step();
        while (attackers_.size() > 100) {
            leave(attackers_.front());
            attackers_.pop_front();
        }
    }
    constexpr auto kTurns = kTicks / PresenceNews::kStepsBetweenTurns + 1;
    EXPECT_GT(news_, kTurns) << "the attack must be felt";
    EXPECT_LE(news_, kTurns * PresenceNews::kMaxChangesPerTurn);
    EXPECT_LT(news_bytes_ / 3, 16'000U) << "bytes per second";
}

TEST_F(ChurnTest, OneDeviceCannotKeepComingBackOnNewConnections) {
    for (int i = 0; i < 300; ++i) {
        auto& visitor = attacker("10.64.0.9");
        hello(visitor);
        step();
        leave(visitor);
    }
    hello(attacker("10.64.0.9"));
    step();
    EXPECT_EQ(world_.player_count(), 1U) << "its arrivals are used up";
    hello(attacker("10.64.0.10"));
    step();
    EXPECT_EQ(world_.player_count(), 2U) << "others still get in";
}

}  // namespace
}  // namespace vw::server
