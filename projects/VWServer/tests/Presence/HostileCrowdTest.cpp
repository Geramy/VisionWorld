#include <VWServer/World/WorldServer.hpp>

#include <VWShared/Net/SocketTransport.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace vw::server {
namespace {

using namespace std::chrono_literals;
using net::SocketTransport;
using Clock = std::chrono::steady_clock;

constexpr auto kServer = SocketTransport::kServer;

/// A world in its own thread and over real sockets, as a server program has it.
class HostileCrowdTest : public testing::Test {
protected:
    void open(const WorldRules& rules) {
        transport_.emplace(SocketTransport::listen("127.0.0.1", 0, rules.max_connections()));
        port_ = transport_->port();
        server_ = std::jthread{[this, rules](const std::stop_token& stop) { serve(rules, stop); }};
    }

    void serve(const WorldRules& rules, const std::stop_token& stop) {
        WorldServer world{*transport_, rules};
        TickClock clock{rules.tick_rate_hz, Clock::now()};
        while (!stop.stop_requested()) {
            std::this_thread::sleep_until(clock.next_step_at());
            if (clock.take_due_steps(Clock::now()) > 0) {
                world.step(Clock::now());
            }
            transport_->flush();
        }
    }

    [[nodiscard]] SocketTransport connect() const {
        return SocketTransport::connect("127.0.0.1", port_, 10s);
    }

    static void hello(SocketTransport& from) {
        from.send(kServer, packets::VWHelloPacket{kProtocolVersion, std::string(64, 'x')});
    }

    static void poll(std::vector<SocketTransport>& crowd) {
        for (auto& one : crowd) {
            one.poll([](PeerId, packets::Channel, ByteView) {});
        }
    }

    static std::ptrdiff_t connected(std::vector<SocketTransport>& crowd) {
        return std::ranges::count_if(crowd, [](auto& one) { return one.peer_count() == 1; });
    }

    /// Joins and leaves as often as one connection takes it, then comes back on another.
    void join_and_leave(const std::stop_token& stop) const {
        while (!stop.stop_requested()) {
            try {
                auto link = connect();
                for (int i = 0; i < 600; ++i) {
                    hello(link);
                    link.send(kServer, packets::VWLeavePacket{});
                }
                link.flush();
                std::this_thread::sleep_for(50ms);
            } catch (const std::runtime_error&) {
                // The server was busy with the others.
            }
        }
    }

    std::optional<SocketTransport> transport_;
    std::uint16_t port_ = 0;
    std::jthread server_;
};

TEST_F(HostileCrowdTest, NobodyIsThrownOutByOthersWhoJoinAndLeave) {
    open({.connections_per_device = 0});
    std::vector<SocketTransport> players;
    for (int i = 0; i < 20; ++i) {
        players.push_back(connect());
        hello(players.back());
        poll(players);
    }
    std::vector<std::jthread> attackers;
    for (int i = 0; i < 4; ++i) {
        attackers.emplace_back([this](const std::stop_token& stop) { join_and_leave(stop); });
    }
    for (const auto ends_at = Clock::now() + 4s; Clock::now() < ends_at;) {
        poll(players);
        std::this_thread::sleep_for(14ms);
    }
    attackers.clear();
    EXPECT_EQ(connected(players), 20);
}

TEST_F(HostileCrowdTest, ThoseWhoNeverSayHelloDoNotKeepOthersOut) {
    open({.max_players = 8, .max_guests = 8, .hello_timeout = 1s, .connections_per_device = 0});
    std::vector<SocketTransport> silent;
    for (int i = 0; i < 40; ++i) {
        silent.push_back(connect());
        poll(silent);
    }
    EXPECT_LE(connected(silent), 10);
    std::vector<SocketTransport> players;
    for (int i = 0; i < 8; ++i) {
        players.push_back(connect());
        hello(players.back());
        poll(players);
    }
    const auto ends_at = Clock::now() + 20s;
    while (connected(silent) > 0 && Clock::now() < ends_at) {
        poll(players);
        poll(silent);
        std::this_thread::sleep_for(14ms);
    }
    EXPECT_EQ(connected(silent), 0);
    EXPECT_EQ(connected(players), 8);
}

TEST_F(HostileCrowdTest, OneDeviceHoldsOnlyItsShare) {
    open({.connections_per_device = 3});
    std::vector<SocketTransport> crowd;
    for (int i = 0; i < 10; ++i) {
        try {
            crowd.push_back(connect());
            hello(crowd.back());
        } catch (const std::runtime_error&) {
            // Turned away at once, as if the server were full.
        }
    }
    for (const auto ends_at = Clock::now() + 500ms; Clock::now() < ends_at;) {
        poll(crowd);
        std::this_thread::sleep_for(14ms);
    }
    EXPECT_EQ(connected(crowd), 3);
}

}  // namespace
}  // namespace vw::server
