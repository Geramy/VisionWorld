#include "../World/Cities.hpp"

#include <VWClientCore/Friends/FriendsErrand.hpp>
#include <VWClientCore/World/WorldVisit.hpp>
#include <VWShared/Net/LoopbackNetwork.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

constexpr PeerId kServer{1000};
constexpr PersonId kAnn{1};

class FriendsErrandTest : public testing::Test {
protected:
    void pass() {
        server_.poll([&](PeerId, packets::Channel channel, ByteView frame) {
            packets::ServerDispatcher::dispatch(channel, frame, [&](const auto& packet) {
                if constexpr (requires { packet.deed(); }) {
                    if constexpr (std::is_same_v<decltype(packet.deed()), const land::FriendRequest&>) {
                        asked_.push_back(packet);
                    }
                }
            });
        });
        static_cast<void>(visit_.receive());
        visit_.run(errand_);
    }
    void enter(PersonId person) {
        server_.send(kAnnsHeadset, packets::VWWelcomePacket{
                                       PlayerId{5}, 30, kCities.place(0, 0, {512, 0, 512}), person});
        pass();
    }

    static constexpr PeerId kAnnsHeadset{1};

    net::LoopbackNetwork network_;
    net::LoopbackTransport server_ = network_.attach(kServer);
    net::LoopbackTransport client_ = network_.attach(kAnnsHeadset);
    std::uint32_t visits_ = 0;
    WorldVisit<net::LoopbackTransport> visit_{client_, kServer, visits_, "Ann"};
    FriendsLink link_;
    FriendsErrand errand_{link_};
    std::vector<packets::VWFriendRequestPacket> asked_;
};

TEST_F(FriendsErrandTest, CarriesWishesThereAndNewsBack) {
    enter(kAnn);
    EXPECT_FALSE(link_.view()->is_guest);
    const auto before = link_.view();
    pass();
    EXPECT_EQ(link_.view(), before) << "nothing new";

    link_.wish(land::AskFriend{PersonId{2}});
    pass();
    pass();
    ASSERT_EQ(asked_.size(), 1U);
    server_.send(kAnnsHeadset, packets::VWLandAnswerPacket::refused(asked_.front().request(),
                                                                    land::Refusal::TooOften));
    server_.send(kAnnsHeadset, packets::VWFriendsPacket{
                                   {.friends = {{PersonId{2}, "Bob", land::FriendState::Friends, {}}},
                                    .blocked = {},
                                    .openness = land::Openness::City}});
    pass();
    EXPECT_EQ(link_.take_refusal(), land::Refusal::TooOften);
    EXPECT_EQ(link_.view()->friends.state_of(PersonId{2}), land::FriendState::Friends);
}

TEST_F(FriendsErrandTest, LeavesAnswersAboutLandToWhoeverAsked) {
    enter(kAnn);
    LandLink land;
    land.begin_visit();
    land.ask(kCities.place(0, 0, {8, 0, 8}));
    land.ask(land::DissolveGroup{.group = GroupId{3}});
    visit_.exchange_land(land);
    link_.wish(land::AskFriend{PersonId{2}});
    pass();
    pass();
    ASSERT_EQ(asked_.size(), 1U);
    // Requests of one visit count up, so the one before was about the group.
    const auto request = asked_.front().request();
    server_.send(kAnnsHeadset,
                 packets::VWLandAnswerPacket::refused(request - 1, land::Refusal::NotMember));
    server_.send(kAnnsHeadset,
                 packets::VWLandAnswerPacket::refused(request, land::Refusal::TooOften));
    pass();
    visit_.exchange_land(land);
    EXPECT_EQ(link_.take_refusal(), land::Refusal::TooOften);
    const auto answer = land.take_answer();
    ASSERT_TRUE(answer);
    EXPECT_EQ(answer->refusal, land::Refusal::NotMember);
}

TEST_F(FriendsErrandTest, KnowsAGuest) {
    enter(PersonId{});
    EXPECT_TRUE(link_.view()->is_guest);
    EXPECT_TRUE(link_.view()->people.empty());
}

TEST_F(FriendsErrandTest, RemovesThePlayerOnlyWhenTheServerHasDoneSo) {
    enter(kAnn);
    const auto answer_to = [&](land::FriendRequest wish, auto answer) {
        link_.wish(std::move(wish));
        pass();
        pass();
        server_.send(kAnnsHeadset, answer(asked_.back().request()));
        pass();
        return link_.removal();
    };
    const auto refuse = [](std::uint32_t request) {
        return packets::VWLandAnswerPacket::refused(request, land::Refusal::TooOften);
    };
    const auto agree = [](std::uint32_t request) {
        return packets::VWLandAnswerPacket::done(request, 0);
    };
    EXPECT_EQ(answer_to(land::RemoveMe{}, refuse), Removal::None);
    EXPECT_EQ(answer_to(land::AskFriend{PersonId{2}}, agree), Removal::None);
    EXPECT_EQ(answer_to(land::RemoveMe{}, agree), Removal::Underway);
}

TEST_F(FriendsErrandTest, ForgetsWishesFromBeforeTheVisit) {
    link_.wish(land::AskFriend{PersonId{2}});
    const FriendsErrand next{link_};
    EXPECT_TRUE(link_.take_wishes().empty());
}

}  // namespace
}  // namespace vw::client
