#include <VWClientCore/Loose/LooseLink.hpp>

#include <VWClientCore/World/WorldClient.hpp>
#include <VWLoose/Holding/Hold.hpp>
#include <VWLoose/News/LooseWire.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>
#include <VWShared/Packets/Objects/VWLooseGripPacket.hpp>
#include <VWShared/Packets/Objects/VWLooseHandsPacket.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

namespace vw::client {
namespace {

constexpr PeerId kServer{1000};
constexpr PeerId kVisitor{1};

/// A grip for a thing, as the drawing thread would post it.
packets::VWLooseGripPacket grip_for(std::uint32_t thing, bool is_taking) {
    const loose::Hold hold{.who = PlayerId{1},
                           .hand = loose::Hand::Right,
                           .thing = physics::BodyId{thing},
                           .wish = {.place = globe::Place::above({0.0, 0.0, 1.0}, 1.0),
                                    .turn = {},
                                    .speed = {},
                                    .spin = {}}};
    return packets::VWLooseGripPacket{loose::LooseWire::write(hold, thing), is_taking};
}

class LooseLinkTest : public testing::Test {
protected:
    net::LoopbackNetwork network_;
    net::LoopbackTransport server_ = network_.attach(kServer);
    net::LoopbackTransport transport_ = network_.attach(kVisitor);
    WorldClient<net::LoopbackTransport> client_{transport_, kServer};
    LooseLink link_;

    /// What the server would receive, as packet ids.
    std::vector<std::uint8_t> what_the_server_hears() {
        std::vector<std::uint8_t> ids;
        server_.poll([&](PeerId, packets::Channel, ByteView frame) {
            ids.push_back(static_cast<std::uint8_t>(frame[0]));
        });
        return ids;
    }
};

TEST_F(LooseLinkTest, CarriesAGripToTheServer) {
    link_.grab(grip_for(5, true));
    link_.run(client_);
    const auto heard = what_the_server_hears();
    ASSERT_EQ(heard.size(), 1U);
    EXPECT_EQ(heard[0], static_cast<std::uint8_t>(packets::VWLooseGripPacket::kId));
}

TEST_F(LooseLinkTest, CarriesBothGripAndHandsInOrder) {
    link_.grab(grip_for(5, true));
    link_.hands(packets::VWLooseHandsPacket{std::vector<wire::LooseHand>{}});
    link_.run(client_);
    const auto heard = what_the_server_hears();
    ASSERT_EQ(heard.size(), 2U);
    EXPECT_EQ(heard[0], static_cast<std::uint8_t>(packets::VWLooseGripPacket::kId));
    EXPECT_EQ(heard[1], static_cast<std::uint8_t>(packets::VWLooseHandsPacket::kId));
}

TEST_F(LooseLinkTest, BringsTheServerViewBack) {
    // The client has heard nothing, so its view is empty; the link still brings it back.
    link_.run(client_);
    const auto* view = link_.take_view();
    ASSERT_TRUE(view != nullptr);
    EXPECT_TRUE(view->things().empty());
}

TEST_F(LooseLinkTest, BeginsAVisitEmpty) {
    link_.grab(grip_for(5, true));
    link_.begin_visit();
    link_.run(client_);
    EXPECT_TRUE(what_the_server_hears().empty());
}

}  // namespace
}  // namespace vw::client
