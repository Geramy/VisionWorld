#include <VWClientCore/Ownership/LandLink.hpp>

#include <VWClientCore/World/WorldVisit.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

namespace vw::client {
namespace {

class LandLinkTest : public testing::Test {
protected:
    static constexpr PeerId kServer{1000};
    static constexpr PeerId kPlayer{1};

    void exchange() {
        static_cast<void>(visit_.receive());
        visit_.exchange_land(link_);
    }
    /// The numbers of the requests that reached the server since the last call.
    std::vector<std::uint32_t> asked() {
        std::vector<std::uint32_t> numbers;
        server_.poll([&](PeerId, packets::Channel channel, ByteView frame) {
            packets::ServerDispatcher::dispatch(channel, frame, [&](const auto& packet) {
                if constexpr (requires { packet.request(); }) {
                    numbers.push_back(packet.request());
                }
            });
        });
        return numbers;
    }

    net::LoopbackNetwork network_;
    net::LoopbackTransport server_ = network_.attach(kServer);
    net::LoopbackTransport transport_ = network_.attach(kPlayer);
    std::uint32_t visits_ = 0;
    WorldVisit<net::LoopbackTransport> visit_{transport_, kServer, visits_, "Ada"};
    LandLink link_;
};

TEST_F(LandLinkTest, EveryWishGetsItsOwnAnswerOnce) {
    const auto claim = link_.ask(land::LandRequest{land::ClaimCity{{1, 2}, "City"}});
    const auto question = link_.ask(wire::WorldPosition{1, 2, wire::Vec3{8, 0, 8}});
    const auto join = link_.ask(land::GroupRequest{land::JoinGroup{GroupId{3}}});
    EXPECT_TRUE(asked().empty());
    exchange();
    const auto sent = asked();
    ASSERT_EQ(sent.size(), 3U);

    server_.send(kPlayer, packets::VWLandFactsPacket{sent[1], {.state = land::LandState::Road}});
    server_.send(kPlayer,
                 packets::VWLandAnswerPacket::refused(sent[2], land::Refusal::NotInvited));
    server_.send(kPlayer, packets::VWLandAnswerPacket::done(sent[0], 9));
    exchange();
    const auto facts = link_.take_facts();
    ASSERT_TRUE(facts);
    EXPECT_EQ(facts->number, question);
    EXPECT_EQ(facts->facts.state, land::LandState::Road);
    EXPECT_FALSE(link_.take_facts());

    const auto first = link_.take_answer();
    const auto second = link_.take_answer();
    ASSERT_TRUE(first && second);
    EXPECT_EQ(first->number, join);
    EXPECT_EQ(first->refusal, land::Refusal::NotInvited);
    EXPECT_EQ(second->number, claim);
    EXPECT_EQ(second->refusal, std::nullopt);
    EXPECT_EQ(second->made, 9U);
    EXPECT_FALSE(link_.take_answer());
}

TEST_F(LandLinkTest, RightsComeToManagersAndARefusalToOthers) {
    const auto own = link_.ask(AreaId{5});
    exchange();
    server_.send(kPlayer, packets::VWLandAccessPacket{
                              asked().front(), {.area = AreaId{5}, .given = {}, .bans = {}}});
    exchange();
    const auto access = link_.take_access();
    ASSERT_TRUE(access);
    EXPECT_EQ(access->number, own);
    EXPECT_EQ(access->access.area, AreaId{5});

    const auto others = link_.ask(AreaId{6});
    exchange();
    server_.send(kPlayer, packets::VWLandAccessPacket{asked().front(), land::Refusal::NotYours});
    exchange();
    EXPECT_FALSE(link_.take_access());
    const auto answer = link_.take_answer();
    ASSERT_TRUE(answer);
    EXPECT_EQ(answer->number, others);
    EXPECT_EQ(answer->refusal, land::Refusal::NotYours);
}

TEST_F(LandLinkTest, PlansStayReadableWhileNewOnesCome) {
    const auto tell = [&](AreaId city) {
        land::CityPlan plan;
        plan.place = {1, 2};
        plan.city = city;
        plan.name = "City";
        plan.areas = {{.id = city, .owner = std::nullopt, .is_road = false}};
        server_.send(kPlayer, packets::VWCityPacket{std::make_shared<const land::CityPlan>(plan)});
        exchange();
    };
    EXPECT_EQ(link_.city_at({1, 2}), nullptr);
    tell(AreaId{5});
    const auto kept = link_.city_at({1, 2});
    ASSERT_NE(kept, nullptr);
    tell(AreaId{6});
    EXPECT_EQ(link_.city_at({1, 2})->city, AreaId{6});
    EXPECT_EQ(kept->city, AreaId{5});
    EXPECT_EQ(link_.city_at({7, 7}), nullptr);
}

TEST_F(LandLinkTest, OwnLandComesOnceForEachChange) {
    exchange();
    EXPECT_EQ(link_.take_own_land(), nullptr);
    land::OwnArea city;
    city.tiles = land::TileSet::whole_city();
    for (const auto& packet : packets::VWOwnLandPacket::parts_of({city})) {
        server_.send(kPlayer, packet);
    }
    exchange();
    const auto* told = link_.take_own_land();
    ASSERT_NE(told, nullptr);
    EXPECT_EQ((*told)->size(), 1U);
    exchange();
    EXPECT_EQ(link_.take_own_land(), nullptr);
}

TEST_F(LandLinkTest, ANewVisitStartsWithNothing) {
    ASSERT_TRUE(link_.ask(wire::WorldPosition{}));
    link_.begin_visit();
    exchange();
    EXPECT_TRUE(asked().empty());
    const auto* told = link_.take_own_land();
    ASSERT_NE(told, nullptr);
    EXPECT_TRUE((*told)->empty());
}

}  // namespace
}  // namespace vw::client
