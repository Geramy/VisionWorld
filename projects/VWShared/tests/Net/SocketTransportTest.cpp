#include "BlobPacket.hpp"
#include "SocketTransportFixture.hpp"

#include <VWShared/Packets/Core/PacketSets.hpp>

namespace vw::net {
namespace {

using namespace std::chrono_literals;

class SocketTransportTest : public SocketTransportFixture {
protected:
    void check_both_ways(SocketTransport& client) {
        const packets::VWHelloPacket hello{1, "Ada"};
        ASSERT_TRUE(client.send(SocketTransport::kServer, hello));
        client.flush();
        ASSERT_TRUE(serve_until([&] { return !at_server_.empty(); }));
        EXPECT_EQ(at_server_[0].channel, packets::Channel::Reliable);
        EXPECT_EQ(at_server_[0].frame, hello.to_frame());

        const packets::VWAvatarsPacket avatars{7, {}};
        ASSERT_TRUE(server_.send(at_server_[0].from, avatars));
        server_.flush();
        const auto at_client = receive(client, 1);
        ASSERT_EQ(at_client.size(), 1U);
        EXPECT_EQ(at_client[0].from, SocketTransport::kServer);
        EXPECT_EQ(at_client[0].channel, packets::Channel::Unreliable);
        EXPECT_EQ(at_client[0].frame, avatars.to_frame());
    }

    /// Not every machine has IPv6; containers often do not.
    bool listen_on(const std::string& address) {
        try {
            server_ = listen(address);
            return true;
        } catch (const std::runtime_error&) {
            return false;
        }
    }
};

TEST_F(SocketTransportTest, CarriesFramesBothWaysOnTheirChannel) {
    auto client = connect();
    EXPECT_EQ(server_.peer_count(), 1U);
    EXPECT_EQ(client.peer_count(), 1U);
    check_both_ways(client);
}

TEST_F(SocketTransportTest, BelievesNobodyWhoSaysWhoTheyAre) {
    auto client = connect();
    ASSERT_TRUE(client.send(SocketTransport::kServer, packets::VWHelloPacket{1, "Ada"}));
    client.flush();
    ASSERT_TRUE(serve_until([&] { return !at_server_.empty(); }));
    PersonProof proof;
    EXPECT_FALSE(server_.vouches_for(at_server_[0].from, proof));
    proof.person.bytes.fill(1);
    proof.signature.fill(1);
    EXPECT_FALSE(server_.vouches_for(at_server_[0].from, proof));
}

TEST_F(SocketTransportTest, WorksOverIPv6) {
    if (!listen_on("::1")) {
        GTEST_SKIP() << "this machine has no IPv6";
    }
    auto client = connect("::1");
    check_both_ways(client);
}

TEST_F(SocketTransportTest, ListensToIPv4AndIPv6AtOnce) {
    if (!listen_on("::")) {
        GTEST_SKIP() << "this machine has no IPv6";
    }
    auto over_ipv4 = connect("127.0.0.1");
    check_both_ways(over_ipv4);
    at_server_.clear();
    auto by_name = connect("localhost");
    check_both_ways(by_name);
}

TEST_F(SocketTransportTest, GivesANewcomerAFreshId) {
    const auto id_of_next_client = [&] {
        at_server_.clear();
        auto client = connect();
        client.send(SocketTransport::kServer, packets::VWLeavePacket{});
        client.flush();
        EXPECT_TRUE(serve_until([&] { return !at_server_.empty(); }));
        return at_server_.at(0).from;
    };
    const auto first = id_of_next_client();
    EXPECT_TRUE(serve_until([&] { return server_.peer_count() == 0; }));
    EXPECT_EQ(server_.take_departed(), std::vector{first});
    EXPECT_TRUE(server_.take_departed().empty());
    EXPECT_FALSE(server_.send(first, packets::VWLeavePacket{}));
    EXPECT_FALSE(server_.send(first, packets::VWMovePacket{{}}));
    EXPECT_NE(id_of_next_client(), first);
}

TEST_F(SocketTransportTest, CarriesTheLargestFrames) {
    auto client = connect();
    const TcpBlob reliable{packets::kMaxReliableFrameBytes};
    const UdpBlob unreliable{packets::kMaxUnreliableFrameBytes};
    ASSERT_TRUE(client.send(SocketTransport::kServer, reliable));
    ASSERT_TRUE(client.send(SocketTransport::kServer, unreliable));
    EXPECT_FALSE(
        client.send(SocketTransport::kServer, TcpBlob{packets::kMaxReliableFrameBytes + 1}));
    EXPECT_FALSE(
        client.send(SocketTransport::kServer, UdpBlob{packets::kMaxUnreliableFrameBytes + 1}));

    EXPECT_EQ(client.unsent_bytes(PeerId{99}), 0U);

    // The system takes a frame this long in several parts.
    ASSERT_TRUE(serve_until([&] {
        client.flush();
        return at_server_.size() == 2;
    }));
    EXPECT_EQ(client.unsent_bytes(SocketTransport::kServer), 0U);
    for (const auto& message : at_server_) {
        EXPECT_EQ(message.frame, message.channel == packets::Channel::Reliable
                                     ? reliable.to_frame()
                                     : unreliable.to_frame());
    }
}

TEST_F(SocketTransportTest, OnlyWhatTheLineDoesNotTakeIsWaiting) {
    auto client = connect();
    const TcpBlob piece{16 * 1024};
    std::size_t sent = 0;
    // Nobody reads, so the line is full at some time, but not at once.
    while (client.unsent_bytes(SocketTransport::kServer) == 0 && sent < 10'000) {
        ASSERT_TRUE(client.send(SocketTransport::kServer, piece));
        ++sent;
    }
    EXPECT_GT(sent, 3U);
    EXPECT_LT(sent, 10'000U);
    ASSERT_TRUE(serve_until([&] {
        return client.unsent_bytes(SocketTransport::kServer) == 0 && at_server_.size() == sent;
    }));
}

TEST_F(SocketTransportTest, KeepsReliableFramesInOrder) {
    auto client = connect();
    constexpr std::uint64_t kCount = 5'000;
    for (std::uint64_t i = 0; i < kCount; ++i) {
        const packets::VWPlayerLeftPacket numbered{PlayerId{i}};
        ASSERT_TRUE(client.send(SocketTransport::kServer, numbered));
    }
    ASSERT_TRUE(serve_until([&] {
        client.flush();
        return at_server_.size() == kCount;
    }));
    for (std::uint64_t i = 0; i < kCount; ++i) {
        ASSERT_EQ(at_server_[i].frame, packets::VWPlayerLeftPacket{PlayerId{i}}.to_frame());
    }
}

TEST_F(SocketTransportTest, ZeroMaxClientsSetsNoCap) {
    server_ = listen("127.0.0.1", 0);
    const auto first = connect();
    const auto second = connect();
    EXPECT_EQ(server_.peer_count(), 2U);
}

TEST_F(SocketTransportTest, TurnsAwayWhomItHasNoRoomFor) {
    server_ = listen("127.0.0.1", 1);
    const auto first = connect();
    EXPECT_THROW(static_cast<void>(connect()), std::runtime_error);
    EXPECT_EQ(server_.peer_count(), 1U);
    EXPECT_TRUE(server_.take_departed().empty());
}

TEST_F(SocketTransportTest, SaysWhenNobodyAnswers) {
    const auto unused_port = listen("127.0.0.1").port();
    EXPECT_THROW(static_cast<void>(SocketTransport::connect("127.0.0.1", unused_port, 100ms)),
                 std::runtime_error);
}

TEST_F(SocketTransportTest, SaysWhenTheServerIsStuck) {
    const auto started_at = std::chrono::steady_clock::now();
    EXPECT_THROW(static_cast<void>(SocketTransport::connect("127.0.0.1", server_.port(), 100ms)),
                 std::runtime_error);
    EXPECT_LT(std::chrono::steady_clock::now() - started_at, 2s);
}

TEST_F(SocketTransportTest, SaysWhenThePortIsTaken) {
    EXPECT_THROW(static_cast<void>(SocketTransport::listen("127.0.0.1", server_.port(), 1)),
                 std::runtime_error);
}

}  // namespace
}  // namespace vw::net
