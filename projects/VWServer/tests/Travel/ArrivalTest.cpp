#include <VWServer/World/WorldServer.hpp>

#include <VWShared/Core/Protocol.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <list>
#include <vector>

namespace vw::server {
namespace {

using namespace std::chrono_literals;

constexpr PeerId kServer{1000};

class ArrivalTest : public testing::Test {
protected:
    /// Says hello for `count` more people.
    void send_in(std::uint32_t count) {
        for (std::uint32_t i = 0; i < count; ++i) {
            const PeerId peer{static_cast<std::uint32_t>(guests_.size()) + 1};
            guests_.push_back(network_.attach(peer));
            guests_.back().send(kServer, packets::VWHelloPacket{kProtocolVersion, "p"});
        }
    }
    void step() { world_.step(now_ += 33ms); }

    /// Where each was told to begin, in the order in which they came.
    std::vector<packets::VWWelcomePacket> welcomes() {
        std::vector<packets::VWWelcomePacket> all;
        for (auto& guest : guests_) {
            guest.poll([&](PeerId, packets::Channel channel, ByteView frame) {
                packets::ClientDispatcher::dispatch(channel, frame, [&](const auto& packet) {
                    if constexpr (std::same_as<std::decay_t<decltype(packet)>,
                                               packets::VWWelcomePacket>) {
                        all.push_back(packet);
                    }
                });
            });
        }
        return all;
    }

    void expect_walkable(const wire::WorldPosition& place) {
        const auto height = world_.land().height_at(place);
        EXPECT_NEAR(height_of(place), height, 0.001F);
        EXPECT_GE(height, kSeaLevelMetres);
        for (const auto& way : {wire::Vec3{0.5F, 0, 0}, wire::Vec3{0, 0, 0.5F}}) {
            EXPECT_LE(std::abs(world_.land().height_at(moved_by(place, way)) - height), 0.4F);
        }
    }

    net::LoopbackNetwork network_;
    net::LoopbackTransport transport_ = network_.attach(kServer);
    WorldRules rules_;
    WorldServer<net::LoopbackTransport> world_{transport_, rules_};
    std::list<net::LoopbackTransport> guests_;
    TimePoint now_{1h};
};

TEST_F(ArrivalTest, ACrowdStandsBesideEachOtherOnWalkableGround) {
    for (int i = 0; i < 10; ++i) {
        send_in(15);
        step();
    }
    const auto all = welcomes();
    ASSERT_EQ(all.size(), 150U);
    for (const auto& welcome : all) {
        expect_walkable(welcome.spawn());
        EXPECT_LT(length(offset_between(rules_.spawn, welcome.spawn())), StandingPlace::kCrowdMetres);
        for (const auto& other : all) {
            if (other.player() != welcome.player()) {
                EXPECT_GE(length(offset_between(welcome.spawn(), other.spawn())),
                          StandingPlace::kRoomMetres * 0.99F);
            }
        }
    }
}

TEST_F(ArrivalTest, PeopleArriveWhereTheRulesSayAndNotAtTheStart) {
    auto transport = network_.attach(PeerId{1001});
    WorldRules rules;
    rules.arrival = moved_by(rules.spawn, {631.0F, 0.0F, 0.0F});
    WorldServer<net::LoopbackTransport> town{transport, rules};
    for (std::uint32_t i = 0; i < 30; ++i) {
        guests_.push_back(network_.attach(PeerId{i + 1}));
        guests_.back().send(PeerId{1001}, packets::VWHelloPacket{kProtocolVersion, "p"});
    }
    for (int i = 0; i < 5; ++i) {
        town.step(now_ += 33ms);
    }
    const auto all = welcomes();
    ASSERT_EQ(all.size(), 30U);
    for (const auto& welcome : all) {
        // Over the ground, as they stand on land that is higher than the sea.
        const auto way = offset_between(*rules.arrival, welcome.spawn());
        EXPECT_LT(std::hypot(way.x(), way.z()), 8.0F);
    }
}

TEST_F(ArrivalTest, APlaceIsFreeAgainWhenItsOwnerLeaves) {
    send_in(1);
    step();
    const auto first = welcomes().at(0).spawn();
    guests_.front().send(kServer, packets::VWLeavePacket{});
    step();
    send_in(1);
    step();
    EXPECT_EQ(length(offset_between(first, welcomes().at(0).spawn())), 0.0F);
}

}  // namespace
}  // namespace vw::server
