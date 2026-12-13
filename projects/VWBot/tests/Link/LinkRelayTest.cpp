#include <VWBot/Link/LinkRelay.hpp>
#include <VWClientCore/World/WorldVisit.hpp>
#include <VWServer/World/WorldServer.hpp>
#include <VWShared/Net/SocketTransport.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <functional>
#include <thread>

namespace vw::bot {
namespace {

using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;

constexpr net::LinkTimes kImpatient{50ms, 600ms, 5s};

/// A server and a relay in front of it, on real sockets and in real time.
class LinkRelayTest : public testing::Test {
protected:
    void serve_through(const LinkQuality& quality) {
        const auto door = net::SocketAddress::resolve("127.0.0.1", 0).front();
        relay_.emplace(LinkRelay::open(door, door.with_port(transport_.port()), quality, 1));
        running_ = std::jthread{[this](const std::stop_token& stop) {
            for (TickClock clock{30, Clock::now()}; !stop.stop_requested();) {
                relay_->carry(Clock::now());
                if (clock.take_due_steps(Clock::now()) > 0) {
                    world_.step(Clock::now());
                }
                transport_.flush();
                std::this_thread::sleep_for(1ms);
            }
        }};
    }

    net::SocketTransport connect() {
        return net::SocketTransport::connect("127.0.0.1", relay_->port(), 5s, kImpatient);
    }

    /// Where newcomers arrive.
    static wire::WorldPosition world_place() { return server::WorldRules{}.spawn; }

    /// Plays until something happens. False when it does not.
    static bool play_until(net::SocketTransport& transport,
                           client::WorldVisit<net::SocketTransport>& visit,
                           const std::function<bool()>& done) {
        for (const auto give_up_at = Clock::now() + 10s; Clock::now() < give_up_at;) {
            static_cast<void>(visit.receive());
            visit.stand({.place = world_place()}, 0.03F, 0);
            transport.flush();
            if (done()) {
                return true;
            }
            std::this_thread::sleep_for(10ms);
        }
        return false;
    }

    std::uint32_t visits_ = 0;
    net::SocketTransport transport_ = net::SocketTransport::listen("127.0.0.1", 0, 4, kImpatient);
    server::WorldServer<net::SocketTransport> world_{transport_, {}};
    std::optional<LinkRelay> relay_;
    std::jthread running_;
};

TEST_F(LinkRelayTest, LetsAPlayerInOverALossyLink) {
    serve_through(LinkQuality::named("lossy"));
    auto transport = connect();
    client::WorldVisit visit{transport, net::SocketTransport::kServer, visits_, "Far away"};
    EXPECT_TRUE(play_until(transport, visit, [&] { return visit.weather_at(Clock::now()).has_value(); }));
}

TEST_F(LinkRelayTest, ALongBreakEndsTheVisitAndTheNextOneWorks) {
    serve_through({.delay = 5ms, .break_after = 700ms, .break_length = 1'500ms});
    {
        auto transport = connect();
        client::WorldVisit visit{transport, net::SocketTransport::kServer, visits_, "Unlucky"};
        ASSERT_TRUE(play_until(transport, visit, [&] { return visit.is_joined(); }));
        EXPECT_TRUE(play_until(transport, visit, [&] { return !transport.take_departed().empty(); }))
            << "the player must learn that the server cannot hear them";
    }
    auto transport = connect();
    client::WorldVisit visit{transport, net::SocketTransport::kServer, visits_, "Unlucky"};
    EXPECT_TRUE(play_until(transport, visit, [&] { return visit.is_joined(); }));
    EXPECT_TRUE(play_until(transport, visit, [&] { return visit.others_in_view() == 0; }))
        << "the first visit must not stay behind";
}

}  // namespace
}  // namespace vw::bot
