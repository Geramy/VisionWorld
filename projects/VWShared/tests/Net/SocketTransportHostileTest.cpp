#include "RawClient.hpp"
#include "SocketTransportFixture.hpp"

#include <VWShared/Net/WaitingRoom.hpp>
#include <VWShared/Packets/Session/VWLeavePacket.hpp>

namespace vw::net {
namespace {

using namespace std::chrono_literals;

/// What a server makes of clients that do not play by the rules.
class SocketTransportHostileTest : public SocketTransportFixture {
protected:
    UdpTicket ticket_for(RawClient& client) {
        EXPECT_TRUE(serve_until([&] { return client.ticket().has_value(); }));
        return client.ticket().value();
    }

    UdpTicket let_in(RawClient& client) {
        const auto ticket = ticket_for(client);
        const auto before = server_.peer_count();
        client.show(ticket);
        EXPECT_TRUE(serve_until([&] { return server_.peer_count() == before + 1; }));
        return ticket;
    }

    void expect_turned_away(RawClient& client) {
        EXPECT_TRUE(serve_until([&] { return client.is_closed_by_server(); }));
        EXPECT_EQ(server_.peer_count(), 0U);
        EXPECT_TRUE(at_server_.empty());
    }

    const ByteBuffer frame_ = packets::VWLeavePacket{}.to_frame();
};

TEST_F(SocketTransportHostileTest, PutsAFrameSentByteByByteTogether) {
    RawClient client{server_.port()};
    let_in(client);
    const ByteBuffer frame(300, std::byte{7});
    ByteBuffer stream;
    FrameReader::append(frame, stream);
    for (const auto& byte : stream) {
        client.send_tcp(ByteView{&byte, 1});
        server_.poll([&](PeerId, packets::Channel, ByteView received) {
            at_server_.push_back({{}, {}, {received.begin(), received.end()}});
        });
    }
    ASSERT_TRUE(serve_until([&] { return !at_server_.empty(); }));
    ASSERT_EQ(at_server_.size(), 1U);
    EXPECT_EQ(at_server_[0].frame, frame);
}

TEST_F(SocketTransportHostileTest, DropsAPeerThatAnnouncesAnImpossibleFrame) {
    const ByteBuffer one_too_many{std::byte{1}, std::byte{0}, std::byte{1}, std::byte{0}};
    for (const auto& length :
         {ByteBuffer(4, std::byte{0xFF}), ByteBuffer(4, std::byte{0}), one_too_many}) {
        RawClient client{server_.port()};
        let_in(client);
        client.send_tcp(length);
        expect_turned_away(client);
        EXPECT_EQ(server_.take_departed().size(), 1U);
    }
}

TEST_F(SocketTransportHostileTest, IgnoresDatagramsWithoutAValidTicket) {
    RawClient client{server_.port()};
    const auto ticket = ticket_for(client);

    client.send_udp(UdpTicket::random(), frame_);
    const auto almost = ticket.to_wire();
    client.send_udp(UdpTicket{wire::UdpTicket{almost.high(), almost.low() ^ 1U}}, frame_);
    client.send_udp(UdpTicket{wire::UdpTicket{0, 0}}, frame_);
    client.send_udp(frame_);
    client.send_udp(ByteView{});
    client.send_udp(ByteView{Datagram{ticket, {}}.to_bytes()}.first(8));
    serve_a_while();
    EXPECT_EQ(server_.peer_count(), 0U);

    let_in(client);
    EXPECT_TRUE(at_server_.empty());
}

TEST_F(SocketTransportHostileTest, TellsPlayersApartByTheirTicket) {
    RawClient ada{server_.port()};
    const auto ada_ticket = let_in(ada);
    RawClient eve{server_.port()};
    let_in(eve);

    ada.send_udp(ada_ticket, frame_);
    ASSERT_TRUE(serve_until([&] { return at_server_.size() == 1; }));
    EXPECT_EQ(at_server_[0].from, PeerId{1});

    eve.send_udp(UdpTicket::random(), frame_);
    serve_a_while();
    EXPECT_EQ(at_server_.size(), 1U);
}

TEST_F(SocketTransportHostileTest, ForgetsTheTicketOfSomeoneWhoLeft) {
    RawClient client{server_.port()};
    const auto ticket = let_in(client);
    client.reset();
    ASSERT_TRUE(serve_until([&] { return server_.peer_count() == 0; }));
    client.send_udp(ticket, frame_);
    serve_a_while();
    EXPECT_EQ(server_.peer_count(), 0U);
    EXPECT_TRUE(at_server_.empty());
}

TEST_F(SocketTransportHostileTest, IgnoresADatagramThatIsTooLong) {
    RawClient client{server_.port()};
    const auto ticket = let_in(client);
    client.send_udp(ticket, ByteBuffer(packets::kMaxUnreliableFrameBytes + 1));
    client.send_udp(ticket, frame_);
    ASSERT_TRUE(serve_until([&] { return !at_server_.empty(); }));
    EXPECT_EQ(at_server_.size(), 1U);
    EXPECT_EQ(at_server_[0].frame, frame_);
}

TEST_F(SocketTransportHostileTest, HearsNothingMoreFromAPeerItDropped) {
    RawClient client{server_.port()};
    let_in(client);
    for (int i = 0; i < 100; ++i) {
        client.send_frame(frame_);
    }
    auto heard = 0;
    for (const auto ends_at = std::chrono::steady_clock::now() + 200ms;
         std::chrono::steady_clock::now() < ends_at;) {
        server_.poll([&](PeerId from, packets::Channel, ByteView) {
            ++heard;
            server_.drop(from);
        });
    }
    EXPECT_EQ(heard, 1);
    EXPECT_EQ(server_.peer_count(), 0U);
    expect_turned_away(client);
}

TEST_F(SocketTransportHostileTest, TurnsAwayWhoSpeaksBeforeShowingTheTicket) {
    RawClient client{server_.port()};
    ticket_for(client);
    client.send_frame(frame_);
    expect_turned_away(client);
    EXPECT_TRUE(server_.take_departed().empty());
}

TEST_F(SocketTransportHostileTest, TurnsAwayWhoNeverShowsTheTicket) {
    server_ = listen("127.0.0.1", 4, {1s, 10s, 50ms});
    RawClient client{server_.port()};
    ticket_for(client);
    expect_turned_away(client);
    EXPECT_TRUE(server_.take_departed().empty());
}

TEST_F(SocketTransportHostileTest, LetsOthersInWhileManyDoNotShowTheirTicket) {
    std::vector<RawClient> crowd;
    for (std::size_t i = 0; i < WaitingRoom::kMaxWaiting; ++i) {
        crowd.emplace_back(server_.port());
        server_.poll([](PeerId, packets::Channel, ByteView) {});
    }
    const auto began_at = std::chrono::steady_clock::now();
    EXPECT_EQ(connect().peer_count(), 1U);
    EXPECT_LT(std::chrono::steady_clock::now() - began_at, 2s);
    EXPECT_TRUE(serve_until([&] { return crowd.front().is_closed_by_server(); }));
    ticket_for(crowd.back());
    EXPECT_FALSE(crowd.back().is_closed_by_server());
}

TEST_F(SocketTransportHostileTest, SendsNothingToAMachineThatDidNotConnect) {
    // To a server on an IPv6 address these are two machines.
    server_ = listen("::");
    RawClient client{server_.port()};
    const auto ticket = ticket_for(client);
    const auto server = SocketAddress::resolve("::1", server_.port()).front();
    auto another = UdpSocket::towards(server);
    const auto knock = packets::VWKeepAlivePacket{}.to_frame();
    testing::internal::CaptureStderr();
    for (int i = 0; i < 3; ++i) {
        another.send(server, Datagram{ticket, knock}.to_bytes());
    }
    serve_a_while();
    EXPECT_EQ(testing::internal::GetCapturedStderr(),
              "refused: ::1 sent datagrams for the connection of ::ffff:127.0.0.1\n");
    EXPECT_EQ(server_.peer_count(), 0U);
    another.receive([](const auto&, ByteView) { ADD_FAILURE() << "an answer"; });

    let_in(client);
    EXPECT_EQ(server_.peer_count(), 1U);
}

TEST_F(SocketTransportHostileTest, OneHostHoldsOnlyAFewConnectionsWithoutATicket) {
    // The server sees those who come to an IPv6 address over IPv4 as another host.
    server_ = listen("::");
    std::vector<RawClient> crowd;
    for (std::size_t i = 0; i < WaitingRoom::kMaxFromOneHost + 3; ++i) {
        crowd.emplace_back(server_.port());
        server_.poll([](PeerId, packets::Channel, ByteView) {});
    }
    for (std::size_t i = 0; i < 3; ++i) {
        EXPECT_TRUE(serve_until([&] { return crowd[i].is_closed_by_server(); })) << i;
    }
    for (std::size_t i = 3; i < crowd.size(); ++i) {
        let_in(crowd[i]);
        if (server_.peer_count() == 4) {
            break;
        }
    }
    EXPECT_EQ(server_.peer_count(), 4U);
}

}  // namespace
}  // namespace vw::net
