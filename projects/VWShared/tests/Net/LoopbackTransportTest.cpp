#include <VWShared/Net/LoopbackTransport.hpp>

#include <VWShared/Core/Protocol.hpp>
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

VWMovePacket move(std::uint32_t sequence) {
    return VWMovePacket{wire::Move{sequence, 0, {}, {}, 0}};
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

    std::pair<LoopbackTransport, LoopbackTransport> ends_ = LoopbackTransport::make_pair(kHeadset, kServer);
    LoopbackTransport& headset_ = ends_.first;
    LoopbackTransport& server_ = ends_.second;
};

class JoinHandler {
public:
    JoinHandler(LoopbackTransport& transport, PeerId from) : transport_(transport), from_(from) {}

    void operator()(const VWHelloPacket& hello) {
        if (hello.protocol_version() == kProtocolVersion) {
            transport_.send(from_, VWWelcomePacket{PlayerId{5}, 30, {}});
        }
    }
    void operator()(const VWMovePacket&) {}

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
        packets::ClientDispatcher::dispatch(
            channel, frame, [&](const VWWelcomePacket& welcome) { player = welcome.player(); });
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

TEST_F(LoopbackTransportTest, RefusesUnknownPeersAndOversizedFrames) {
    EXPECT_FALSE(headset_.send(PeerId{99}, move(1)));
    EXPECT_FALSE(headset_.send(kServer, VWHelloPacket{1, std::string(kMaxReliableFrameBytes, 'a')}));
    EXPECT_TRUE(received_moves().empty());
}

TEST(LoopbackTransportLifetimeTest, RefusesToSendWhenTheOtherEndIsGone) {
    std::optional ends{LoopbackTransport::make_pair(kHeadset, kServer)};
    LoopbackTransport headset = std::move(ends->first);
    ends.reset();
    EXPECT_FALSE(headset.send(kServer, move(1)));
}

}  // namespace
}  // namespace vw::net
