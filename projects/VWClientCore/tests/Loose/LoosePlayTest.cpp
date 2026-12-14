#include <VWClientCore/Loose/LoosePlay.hpp>

#include <VWClientCore/World/WorldClient.hpp>
#include <VWLoose/News/LooseWire.hpp>
#include <VWLoose/Things/LooseCatalogue.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>
#include <VWShared/Packets/Objects/VWLooseGripPacket.hpp>
#include <VWShared/Packets/Objects/VWLooseNewsPacket.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

namespace vw::client {
namespace {

constexpr PeerId kServer{1000};
constexpr PeerId kVisitor{1};
constexpr PlayerId kAda{1};
constexpr physics::BodyId kBall{5};

/// A ball lying still, as the server would tell of it.
physics::BodyView ball_at(const globe::Place& where) {
    physics::BodyView view;
    view.card = {kBall, loose::LooseCatalogue::number(loose::LooseKind::Ball)};
    view.place = where;
    view.is_asleep = true;
    return view;
}

class LoosePlayTest : public testing::Test {
protected:
    net::LoopbackNetwork network_;
    net::LoopbackTransport server_ = network_.attach(kServer);
    net::LoopbackTransport transport_ = network_.attach(kVisitor);
    WorldClient<net::LoopbackTransport> client_{transport_, kServer};
    LooseLink link_;
    LoosePlay play_{link_};

    globe::LocalFrame frame_ =
        globe::LocalFrame::facing_north(globe::Place::above({0.0, 0.0, 1.0}, 0.0));

    /// Tells the client of a ball, so the link brings it back to the play.
    void tell_of_ball(const globe::Place& where) {
        packets::VWLooseNewsPacket::News news{.server_tick = 1,
                                              .things = {loose::LooseWire::write(ball_at(where))},
                                              .holders = {},
                                              .gone = {}};
        server_.send(kVisitor, packets::VWLooseNewsPacket{std::move(news)});
        client_.receive();
        link_.run(client_);
    }

    std::vector<std::uint8_t> what_the_server_hears() {
        std::vector<std::uint8_t> ids;
        server_.poll([&](PeerId, packets::Channel, ByteView frame) {
            ids.push_back(static_cast<std::uint8_t>(frame[0]));
        });
        return ids;
    }
};

TEST_F(LoosePlayTest, BringsTheServerViewAndRunsOnIt) {
    play_.become(kAda);
    tell_of_ball(frame_.at({0.5, 0.11, 0.0}));
    OwnThings<DeviceLand>::Hands hands{};
    hands[1].place = frame_.at({0.5, 0.4, 0.0});
    play_.update(frame_.at({0.0, 0.0, 0.0}), hands, 1.0F / 30.0F);
    EXPECT_TRUE(play_.has_view());
    EXPECT_FALSE(play_.view().things().empty());
}

TEST_F(LoosePlayTest, DoesNothingBeforeTheServerHasSaidAnything) {
    OwnThings<DeviceLand>::Hands hands{};
    play_.update(frame_.at({0.0, 0.0, 0.0}), hands, 1.0F / 30.0F);
    EXPECT_FALSE(play_.has_view());
    EXPECT_TRUE(what_the_server_hears().empty());
}

TEST_F(LoosePlayTest, GrabbingAndMovingAtNinetyHzTicksAtThirtyAndShowsLocally) {
    play_.become(kAda);
    tell_of_ball(frame_.at({0.5, 0.11, 0.0}));
    OwnThings<DeviceLand>::Hands hands{};
    hands[1].place = frame_.at({0.5, 0.11, 0.0});
    play_.update(frame_.at({0.0, 0.0, 0.0}), hands, 1.0F / 30.0F);

    ASSERT_TRUE(play_.grab(loose::Hand::Right, kBall, hands[1]));
    hands[1].place = frame_.at({0.5, 0.9, 0.0});
    // Three frames at 90 Hz = one 30 Hz physics tick -> exactly one hands packet.
    for (int i = 0; i < 3; ++i) {
        play_.update(frame_.at({0.0, 0.0, 0.0}), hands, 1.0F / 90.0F);
        link_.run(client_);
    }
    const auto heard = what_the_server_hears();
    const auto hands_packets = std::ranges::count(
        heard, static_cast<std::uint8_t>(packets::PacketId::LooseHands));
    EXPECT_EQ(hands_packets, 1);
    ASSERT_EQ(play_.shown().size(), 1U);
    EXPECT_GT(frame_.from(play_.shown()[0].place).y, 0.5);

    play_.release(loose::Hand::Right, hands[1]);
    play_.update(frame_.at({0.0, 0.0, 0.0}), hands, 1.0F / 30.0F);
    link_.run(client_);
    const auto after = what_the_server_hears();
    EXPECT_GE(std::ranges::count(after, static_cast<std::uint8_t>(packets::PacketId::LooseGrip)), 1);
}

TEST_F(LoosePlayTest, PinchNearBallClaimsPinchGrabsAndReleases) {
    play_.become(kAda);
    tell_of_ball(frame_.at({0.5, 0.5, 0.0}));
    OwnThings<DeviceLand>::Hands hands{};
    hands[1].place = frame_.at({0.5, 0.5, 0.0});
    play_.update(frame_.at({0.0, 0.0, 0.0}), hands, 1.0F / 30.0F);

    PinchClaims claims;
    HeldPinches pinching;
    pinching.other = Pinch{.number = 7, .hand = client::Hand::Right};
    claims.update(pinching);
    play_.watch_pinches(claims, hands);
    EXPECT_EQ(claims.taker_of(7), "loose");

    hands[1].place = frame_.at({0.5, 1.2, 0.0});
    play_.update(frame_.at({0.0, 0.0, 0.0}), hands, 1.0F / 30.0F);
    ASSERT_EQ(play_.shown().size(), 1U);
    EXPECT_GT(frame_.from(play_.shown()[0].place).y, 0.8);

    // End pinch -> releases the ball.
    claims.update(HeldPinches{});
    play_.watch_pinches(claims, hands);
    play_.update(frame_.at({0.0, 0.0, 0.0}), hands, 1.0F / 30.0F);
    link_.run(client_);
    const auto heard = what_the_server_hears();
    EXPECT_GE(std::ranges::count(heard, static_cast<std::uint8_t>(packets::PacketId::LooseGrip)), 2);
}

}  // namespace
}  // namespace vw::client
