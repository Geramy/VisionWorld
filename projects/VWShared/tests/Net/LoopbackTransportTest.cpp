#include <VWShared/Net/LoopbackNetwork.hpp>

#include <VWShared/Core/Protocol.hpp>
#include <VWShared/Land/CityGrid.hpp>
#include <VWShared/Packets/Core/PacketSets.hpp>

#include <gtest/gtest.h>

#include <optional>
#include <vector>

namespace vw::net {
namespace {

using packets::Channel;
using packets::VWHelloPacket;
using packets::VWMovePacket;
using packets::VWWelcomePacket;

constexpr PeerId kHeadset{1};
constexpr PeerId kServer{2};
const auto kPlace = land::CityGrid{}.place(0, 0, {});

VWMovePacket move(std::uint32_t sequence) {
    return VWMovePacket{wire::Move{sequence, 0, kPlace, {}, 0}};
}

class LoopbackTransportTest : public testing::Test {
protected:
    std::vector<std::uint32_t> received_moves() {
        std::vector<std::uint32_t> sequences;
        server_.poll([&](PeerId, Channel, ByteView frame) {
            sequences.push_back(VWMovePacket::parse(frame.subspan(1))->move().sequence());
        });
        return sequences;
    }

    LoopbackNetwork network_;
    LoopbackTransport headset_ = network_.attach(kHeadset);
    LoopbackTransport server_ = network_.attach(kServer);
};

class JoinHandler {
public:
    JoinHandler(LoopbackTransport& transport, PeerId from) : transport_(transport), from_(from) {}

    void operator()(const VWHelloPacket& hello) {
        if (hello.protocol_version() == kProtocolVersion) {
            transport_.send(from_, VWWelcomePacket{PlayerId{5}, 30, kPlace});
        }
    }
    void operator()(const auto&) {}

private:
    LoopbackTransport& transport_;
    PeerId from_;
};

TEST_F(LoopbackTransportTest, HeadsetJoinsServer) {
    ASSERT_TRUE(headset_.send(kServer, VWHelloPacket{kProtocolVersion, "Ada"}));
    server_.poll([&](PeerId from, Channel channel, ByteView frame) {
        EXPECT_EQ(from, kHeadset);
        packets::ServerDispatcher::dispatch(channel, frame, JoinHandler{server_, from});
    });

    std::optional<PlayerId> player;
    headset_.poll([&](PeerId from, Channel channel, ByteView frame) {
        EXPECT_EQ(from, kServer);
        packets::ClientDispatcher::dispatch(channel, frame, [&]<typename Packet>(const Packet& packet) {
            if constexpr (std::same_as<Packet, VWWelcomePacket>) {
                player = packet.player();
            }
        });
    });
    EXPECT_EQ(player, PlayerId{5});
}

TEST_F(LoopbackTransportTest, DropsTheOldestMovesWhenTheReceiverIsSlow) {
    constexpr auto kLimit = static_cast<std::uint32_t>(LoopbackTransport::kMaxQueuedUnreliable);
    for (std::uint32_t i = 0; i < kLimit + 10; ++i) {
        ASSERT_TRUE(headset_.send(kServer, move(i)));
    }
    const auto sequences = received_moves();
    ASSERT_EQ(sequences.size(), kLimit);
    EXPECT_EQ(sequences.front(), 10U);
    EXPECT_EQ(sequences.back(), kLimit + 9);
}

TEST_F(LoopbackTransportTest, OneWhoSendsTooMuchCostsNobodyElseTheirMoves) {
    auto other = network_.attach(PeerId{3});
    ASSERT_TRUE(other.send(kServer, move(1'000)));
    for (std::uint32_t i = 0; i < LoopbackTransport::kMaxQueuedUnreliable + 10; ++i) {
        ASSERT_TRUE(headset_.send(kServer, move(i)));
    }
    EXPECT_EQ(received_moves().front(), 1'000U);
}

TEST_F(LoopbackTransportTest, RefusesUnknownPeersAndOversizedFrames) {
    EXPECT_FALSE(headset_.send(PeerId{99}, move(1)));
    EXPECT_FALSE(headset_.send(kServer, VWHelloPacket{1, std::string(packets::kMaxReliableFrameBytes, 'a')}));
    EXPECT_TRUE(received_moves().empty());
}

TEST_F(LoopbackTransportTest, RefusesToSendToAPeerThatLeft) {
    {
        const auto guest = network_.attach(PeerId{3});
        EXPECT_TRUE(headset_.send(PeerId{3}, move(1)));
    }
    EXPECT_FALSE(headset_.send(PeerId{3}, move(2)));
}

}  // namespace
}  // namespace vw::net
