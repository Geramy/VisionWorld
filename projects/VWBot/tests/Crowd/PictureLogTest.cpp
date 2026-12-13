#include <VWBot/Crowd/PictureLog.hpp>

#include <VWShared/Net/LoopbackNetwork.hpp>

#include <gtest/gtest.h>

namespace vw::bot {
namespace {

using packets::VWAvatarsPacket;

TEST(PictureLogTest, CountsWhatAnyBotGot) {
    constexpr PeerId kServer{1000};
    net::LoopbackNetwork network;
    auto server = network.attach(kServer);
    MadePictures made;
    PictureLog ada{network.attach(PeerId{1}), made};
    PictureLog grace{network.attach(PeerId{2}), made};
    const auto show = [&](std::uint32_t peer, std::uint32_t tick) {
        server.send(PeerId{peer}, VWAvatarsPacket{tick, {wire::AvatarState{}}});
    };
    // Ada loses 11 and Grace 12. The server had no time for 13 to 19, and 21 needed two
    // packets.
    for (const auto tick : {10U, 12U, 20U, 21U, 21U}) {
        show(1, tick);
    }
    for (const auto tick : {11U, 10U, 20U, 21U, 21U}) {
        show(2, tick);
    }
    std::size_t passed_on = 0;
    const auto count = [&](PeerId, packets::Channel, ByteView) { ++passed_on; };
    ada.poll(count);
    grace.poll(count);
    EXPECT_EQ(passed_on, 10U);
    EXPECT_EQ(made.count(), 5U);
    EXPECT_EQ(made.count_since(12), 3U);
    EXPECT_EQ(made.count_since(22), 0U);
}

TEST(PictureLogTest, CountsAcrossTheEndOfTheCounter) {
    MadePictures made;
    made.note(0xFFFF'FFFEU);
    made.note(1U);
    EXPECT_EQ(made.count(), 2U);
    EXPECT_EQ(made.count_since(0), 1U);
}

}  // namespace
}  // namespace vw::bot
