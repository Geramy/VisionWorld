#include <VWLocalNet/Net/EnetTransport.hpp>

#include <VWShared/Packets/Core/PacketSets.hpp>

#include <gtest/gtest.h>

#include <stdexcept>
#include <thread>
#include <vector>

namespace vw::net {
namespace {

using namespace std::chrono_literals;

struct Received {
    PeerId from;
    packets::Channel channel;
    ByteBuffer frame;
};

class EnetTransportTest : public testing::Test {
protected:
    /// Connecting needs the server to answer, so it runs beside it.
    EnetTransport connect() {
        std::optional<EnetTransport> client;
        std::jthread connecting{[&] { client = EnetTransport::connect("127.0.0.1", server_.port(), 2s); }};
        const auto expected = server_.peer_count() + 1;
        receive_until(server_, [&] { return server_.peer_count() == expected; });
        connecting.join();
        return std::move(*client);
    }

    template <typename Done>
    static std::vector<Received> receive_until(EnetTransport& transport, Done done) {
        std::vector<Received> received;
        const auto give_up_at = std::chrono::steady_clock::now() + 2s;
        while (std::chrono::steady_clock::now() < give_up_at) {
            transport.poll([&](PeerId from, packets::Channel channel, ByteView frame) {
                received.push_back({from, channel, {frame.begin(), frame.end()}});
            });
            if constexpr (std::invocable<Done&>) {
                if (done()) break;
            } else {
                if (received.size() >= done) break;
            }
            std::this_thread::sleep_for(1ms);
        }
        return received;
    }

    EnetTransport server_ = EnetTransport::listen("127.0.0.1", 0, 4);
};

TEST_F(EnetTransportTest, CarriesFramesBothWaysOnTheirChannel) {
    auto client = connect();
    const packets::VWHelloPacket hello{1, "Ada"};
    ASSERT_TRUE(client.send(EnetTransport::kServer, hello));
    client.flush();

    const auto at_server = receive_until(server_, std::size_t{1});
    ASSERT_EQ(at_server.size(), 1U);
    EXPECT_EQ(at_server[0].channel, packets::Channel::Reliable);
    EXPECT_EQ(at_server[0].frame, hello.to_frame());

    const packets::VWAvatarsPacket avatars{7, {}};
    ASSERT_TRUE(server_.send(at_server[0].from, avatars));
    server_.flush();
    const auto at_client = receive_until(client, std::size_t{1});
    ASSERT_EQ(at_client.size(), 1U);
    EXPECT_EQ(at_client[0].from, EnetTransport::kServer);
    EXPECT_EQ(at_client[0].channel, packets::Channel::Unreliable);
}

TEST_F(EnetTransportTest, GivesANewcomerAFreshId) {
    const auto id_of_next_client = [&] {
        auto client = connect();
        client.send(EnetTransport::kServer, packets::VWLeavePacket{});
        client.flush();
        const auto received = receive_until(server_, std::size_t{1});
        EXPECT_EQ(received.size(), 1U);
        return received.at(0).from;
    };
    const auto first = id_of_next_client();
    receive_until(server_, [&] { return server_.peer_count() == 0; });
    EXPECT_EQ(server_.peer_count(), 0U);
    EXPECT_EQ(server_.take_departed(), std::vector{first});
    EXPECT_TRUE(server_.take_departed().empty());
    EXPECT_FALSE(server_.send(first, packets::VWLeavePacket{}));
    EXPECT_NE(id_of_next_client(), first);
}

TEST_F(EnetTransportTest, SaysWhenNobodyAnswers) {
    const auto unused_port = EnetTransport::listen("127.0.0.1", 0, 1).port();
    EXPECT_THROW(static_cast<void>(EnetTransport::connect("127.0.0.1", unused_port, 100ms)),
                 std::runtime_error);
}

TEST_F(EnetTransportTest, SaysWhenThePortIsTaken) {
    EXPECT_THROW(static_cast<void>(EnetTransport::listen("127.0.0.1", server_.port(), 1)),
                 std::runtime_error);
}

}  // namespace
}  // namespace vw::net
