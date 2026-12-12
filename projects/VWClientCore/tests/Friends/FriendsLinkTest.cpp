#include <VWClientCore/Friends/FriendsLink.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

constexpr PersonId kAnn{1};
constexpr PlayerId kAnnsPlayer{11};
constexpr PlayerId kStranger{12};

FriendsView with_ann(std::optional<PlayerId> may_come_to) {
    FriendsView view;
    view.friends(packets::VWFriendsPacket{
        {.friends = {{kAnn, "Ann", land::FriendState::Friends, {}}}, .blocked = {}, .openness = {}}});
    view.friends(packets::VWFriendPresencePacket{
        kAnn, {.is_online = true, .city = {}, .city_name = {}, .player = may_come_to}});
    view.people = {{kAnnsPlayer, kAnn}};
    return view;
}

TEST(FriendsViewTest, AnswersForSomeoneInTheWorld) {
    const auto view = with_ann(kAnnsPlayer);
    EXPECT_EQ(view.state_of(kAnnsPlayer), land::FriendState::Friends);
    EXPECT_TRUE(view.may_go_to(kAnnsPlayer));
    EXPECT_FALSE(view.has_blocked(kAnnsPlayer));
    EXPECT_EQ(view.state_of(kStranger), std::nullopt);
    EXPECT_FALSE(view.may_go_to(kStranger));
    EXPECT_FALSE(with_ann(std::nullopt).may_go_to(kAnnsPlayer));
}

TEST(FriendsLinkTest, CarriesWishesOnceAndViewsAgain) {
    FriendsLink link;
    EXPECT_TRUE(link.view()->people.empty());
    link.show(std::make_shared<const FriendsView>(with_ann(std::nullopt)));
    EXPECT_EQ(link.view()->person_of(kAnnsPlayer), kAnn);
    EXPECT_EQ(link.view()->person_of(kAnnsPlayer), kAnn);

    link.wish(land::AskFriend{kAnn});
    link.wish(land::EndFriendship{kAnn});
    EXPECT_EQ(link.take_wishes().size(), 2U);
    EXPECT_TRUE(link.take_wishes().empty());
    link.refuse(land::Refusal::TooOften);
    EXPECT_EQ(link.take_refusal(), land::Refusal::TooOften);
    EXPECT_EQ(link.take_refusal(), std::nullopt);
}

TEST(FriendsLinkTest, KeepsNoEndlessListOfWishes) {
    FriendsLink link;
    for (int i = 0; i < 1'000; ++i) {
        link.wish(land::AskFriend{kAnn});
    }
    EXPECT_LE(link.take_wishes().size(), 20U);
}

}  // namespace
}  // namespace vw::client
