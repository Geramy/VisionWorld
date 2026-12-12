#include <VWClientCore/Friends/FriendDeeds.hpp>

#include <gtest/gtest.h>

#include <memory>

namespace vw::client {
namespace {

class FriendDeedsTest : public testing::Test {
protected:
    static constexpr PersonId kGrace{70};

    void show(land::OwnFriends all) {
        auto view = std::make_shared<FriendsView>();
        view->friends(packets::VWFriendsPacket{std::move(all)});
        link_->show(std::move(view));
    }
    void show(land::FriendState state) {
        land::OwnFriends all;
        all.friends.push_back({kGrace, "Grace", state, {}});
        show(all);
    }

    std::shared_ptr<FriendsLink> link_ = std::make_shared<FriendsLink>();
    FriendDeeds deeds_{link_};
};

TEST_F(FriendDeedsTest, SaysOnceThatTheOtherIsAskedOrAFriend) {
    show(land::FriendState::YouAsked);
    EXPECT_EQ(deeds_.take_notice(), "") << "that was not asked here";

    show(land::OwnFriends{});
    deeds_.wish(land::AskFriend{kGrace});
    EXPECT_EQ(link_->take_wishes().size(), 1U);
    EXPECT_EQ(deeds_.take_notice(), "") << "the server has not answered";
    show(land::FriendState::YouAsked);
    EXPECT_EQ(deeds_.take_notice(), "They can see now that you asked.");
    EXPECT_EQ(deeds_.take_notice(), "");

    show(land::FriendState::Friends);
    EXPECT_EQ(deeds_.take_notice(), "You are friends now.");
    EXPECT_EQ(deeds_.take_notice(), "");
}

TEST_F(FriendDeedsTest, SaysWhyNot) {
    link_->refuse(land::Refusal::TooOften);
    EXPECT_EQ(deeds_.take_notice(), "") << "that is for the page";
    deeds_.wish(land::AskFriend{kGrace});
    EXPECT_NE(deeds_.take_notice(), "");
    EXPECT_FALSE(link_->take_refusal());
}

TEST_F(FriendDeedsTest, SaysThatSomeoneIsBlocked) {
    deeds_.wish(land::BlockPerson{kGrace, "Grace"});
    EXPECT_EQ(deeds_.take_notice(), "");
    land::OwnFriends all;
    all.blocked.push_back({kGrace, "Grace"});
    show(all);
    EXPECT_NE(deeds_.take_notice(), "");
}

}  // namespace
}  // namespace vw::client
