#include <VWShared/Net/WaitingRoom.hpp>

#include <gtest/gtest.h>

#include <cstdint>

namespace vw::net {
namespace {

using namespace std::chrono_literals;

/// Names the host after the port, in hundreds. Cannot tell for ports below 100.
struct FakeNetwork {
    [[nodiscard]] std::string host_of(const SocketAddress& tcp_peer) const {
        return tcp_peer.port() < 100 ? "" : std::to_string(tcp_peer.port() / 100);
    }
};

class WaitingRoomTest : public testing::Test {
protected:
    std::optional<PeerId> add(std::uint16_t port) {
        return room_.add(PeerId{++last_}, SocketAddress::from_ipv4(0x7F000001, port), now_);
    }

    WaitingRoom room_;
    FakeNetwork network_;
    TimePoint now_{1h};
    std::uint64_t last_ = 0;
};

TEST_F(WaitingRoomTest, WhenFullTheOldestGoesButNotBeforeItHadItsChance) {
    for (std::size_t i = 0; i < WaitingRoom::kMaxWaiting; ++i) {
        ASSERT_TRUE(room_.has_room(now_));
        EXPECT_FALSE(add(1));
        now_ += 1ms;
    }
    EXPECT_FALSE(room_.has_room(now_));
    now_ += WaitingRoom::kGrace - std::chrono::milliseconds{WaitingRoom::kMaxWaiting};
    ASSERT_TRUE(room_.has_room(now_));
    EXPECT_EQ(add(1), PeerId{1});
    EXPECT_FALSE(room_.has_room(now_));
}

TEST_F(WaitingRoomTest, OneHostCannotFillIt) {
    for (std::size_t i = 0; i < WaitingRoom::kMaxFromOneHost; ++i) {
        add(500);
        add(600);
    }
    EXPECT_TRUE(room_.too_many_from_one_host(network_).empty());
    add(501);
    EXPECT_EQ(room_.too_many_from_one_host(network_), std::vector{PeerId{1}});
    room_.keep_if([](PeerId peer) { return peer != PeerId{1}; });
    EXPECT_TRUE(room_.too_many_from_one_host(network_).empty());
}

TEST_F(WaitingRoomTest, ThoseWhoseHostIsUnknownAreNotTakenForOne) {
    for (std::size_t i = 0; i < 2 * WaitingRoom::kMaxFromOneHost; ++i) {
        add(1);
    }
    EXPECT_TRUE(room_.too_many_from_one_host(network_).empty());
}

}  // namespace
}  // namespace vw::net
