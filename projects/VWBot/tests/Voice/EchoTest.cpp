#include <VWBot/Crowd/Bot.hpp>
#include <VWClientCore/Neighbours/NeighbourErrand.hpp>
#include <VWServer/World/WorldServer.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>
#include <VWShared/Packets/Voice/VWVoicePacket.hpp>

#include <gtest/gtest.h>

#include <cstddef>

namespace vw::bot {
namespace {

using namespace std::chrono_literals;

class EchoTest : public testing::Test {
protected:
    EchoTest() { client_.join("Ann"); }

    /// Returns what came for Ann in that time.
    std::size_t live(std::chrono::milliseconds time) {
        std::size_t heard = 0;
        for (const auto ends_at = now_ + time; now_ < ends_at; now_ += 33ms) {
            world_.land().generator().finish();
            world_.step(now_);
            bot_.step(now_);
            client_.receive(now_);
            errand_.run(client_);
            while (const auto frame = link_.from_neighbours.take()) {
                EXPECT_EQ(frame->second, said_);
                ++heard;
            }
        }
        return heard;
    }

    TimePoint now_ = TimePoint{} + 1h;
    net::LoopbackNetwork network_;
    net::LoopbackTransport server_ = network_.attach(PeerId{1000});
    server::WorldServer<net::LoopbackTransport> world_{server_, server::WorldRules{}};
    Bot<net::LoopbackTransport> bot_{network_.attach(PeerId{1}),
                                     PeerId{1000},
                                     "Echo",
                                     AnyBehaviour::named("stand", 0),
                                     now_,
                                     FriendMaker{},
                                     SmallTalk{},
                                     HandActor{},
                                     2s};
    net::LoopbackTransport transport_ = network_.attach(PeerId{2});
    client::WorldClient<net::LoopbackTransport> client_{transport_, PeerId{1000}};
    client::NeighbourLink link_;
    client::ChatLink chat_;
    client::NeighbourErrand errand_{link_, chat_};
    ByteBuffer said_ =
        packets::VWVoicePacket{wire::VoiceFrame{1, 1, 1}, ByteBuffer(40)}.to_frame();
};

TEST_F(EchoTest, SendsBackWhatSomebodySaidTwoSecondsLater) {
    link_.is_microphone_on = true;
    live(2s);
    const auto* neighbours = link_.neighbours.take();
    ASSERT_NE(neighbours, nullptr);
    ASSERT_EQ(neighbours->size(), 1U);
    ASSERT_TRUE(link_.to_neighbours.post({neighbours->front(), said_}));
    EXPECT_EQ(live(1'900ms), 0U);
    EXPECT_EQ(live(300ms), 1U);
    EXPECT_EQ(live(3s), 0U);
}

}  // namespace
}  // namespace vw::bot
