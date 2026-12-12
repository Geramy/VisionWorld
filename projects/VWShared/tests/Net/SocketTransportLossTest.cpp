#include "BlobPacket.hpp"
#include "RawClient.hpp"
#include "SocketTransportFixture.hpp"

#include <VWShared/Packets/Session/VWLeavePacket.hpp>

namespace vw::net {
namespace {

using namespace std::chrono_literals;

constexpr LinkTimes kImpatient{20ms, 200ms, 200ms};

/// How a transport learns that a peer is gone.
class SocketTransportLossTest : public SocketTransportFixture {
protected:
    bool loses_its_only_peer() {
        return serve_until([&] { return server_.peer_count() == 0; }) &&
               server_.take_departed().size() == 1;
    }
};

TEST_F(SocketTransportLossTest, NoticesACrashedClient) {
    RawClient client{server_.port()};
    ASSERT_TRUE(serve_until([&] { return client.ticket().has_value(); }));
    client.show(*client.ticket());
    ASSERT_TRUE(serve_until([&] { return server_.peer_count() == 1; }));

    client.send_frame(packets::VWLeavePacket{}.to_frame());
    ASSERT_TRUE(serve_until([&] { return at_server_.size() == 1; }));
    client.reset();
    EXPECT_TRUE(loses_its_only_peer());
}

TEST_F(SocketTransportLossTest, NoticesASilentClient) {
    server_ = listen("127.0.0.1", 4, kImpatient);
    const auto client = connect("127.0.0.1", kImpatient);
    EXPECT_EQ(server_.peer_count(), 1U);
    EXPECT_TRUE(loses_its_only_peer());
}

TEST_F(SocketTransportLossTest, KeepsAnIdleClientThatIsStillThere) {
    server_ = listen("127.0.0.1", 4, kImpatient);
    auto client = connect("127.0.0.1", kImpatient);
    const auto ends_at = std::chrono::steady_clock::now() + 3 * kImpatient.silence_limit;
    serve_until([&] {
        EXPECT_EQ(client.poll([](PeerId, packets::Channel, ByteView) {}), 0U);
        return std::chrono::steady_clock::now() >= ends_at;
    });
    EXPECT_EQ(server_.peer_count(), 1U);
    EXPECT_EQ(client.peer_count(), 1U);
    EXPECT_TRUE(at_server_.empty());
}

TEST_F(SocketTransportLossTest, NoticesAServerThatStops) {
    auto client = connect();
    server_ = listen("127.0.0.1");
    std::vector<Message> at_client;
    EXPECT_TRUE(poll_until(client, at_client, [&] { return client.peer_count() == 0; }));
    EXPECT_EQ(client.take_departed(), std::vector{SocketTransport::kServer});
    EXPECT_FALSE(client.send(SocketTransport::kServer, packets::VWLeavePacket{}));
}

TEST_F(SocketTransportLossTest, NoticesAServerThatHangs) {
    auto client = connect("127.0.0.1", kImpatient);
    std::vector<Message> at_client;
    EXPECT_TRUE(poll_until(client, at_client, [&] { return client.peer_count() == 0; }));
    EXPECT_EQ(client.take_departed(), std::vector{SocketTransport::kServer});
}

TEST_F(SocketTransportLossTest, DropsAClientThatDoesNotRead) {
    const auto client = connect();
    const TcpBlob frame{packets::kMaxReliableFrameBytes};
    auto sent = 0;
    while (server_.send(PeerId{1}, frame) && sent < 10'000) {
        server_.flush();
        ++sent;
    }
    EXPECT_GT(sent, 3);
    EXPECT_LT(sent, 10'000);
    EXPECT_EQ(server_.take_departed(), std::vector{PeerId{1}});
    EXPECT_EQ(server_.peer_count(), 0U);
}

}  // namespace
}  // namespace vw::net
