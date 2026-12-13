#include <VWClientCore/Options/PeopleOptions.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace vw::client {
namespace {

using Ids = std::vector<std::string>;

class PeopleOptionsTest : public testing::Test {
protected:
    static constexpr PlayerId kGrace{7};
    static constexpr PersonId kGracesNumber{70};

    PeopleOptionsTest() {
        PeopleOptions::add(options_, std::make_shared<FriendDeeds>(friends_),
                           {.write = [this](PersonId person) { written_to_ = person; },
                            .report = [this](PersonId person, const std::string& name) {
                                reported_ = {person, name};
                            }});
    }

    /// Grace is next to the player, who is told this about them.
    void show(land::OwnFriends all, bool is_guest = false) {
        auto view = std::make_shared<FriendsView>();
        view->friends(packets::VWFriendsPacket{std::move(all)});
        view->people = {{kGrace, kGracesNumber}};
        view->is_guest = is_guest;
        friends_->show(std::move(view));
    }
    void show(land::FriendState state) {
        land::OwnFriends all;
        all.friends.push_back({kGracesNumber, "Grace", state, {}});
        show(all);
    }

    [[nodiscard]] Ids ids() const {
        Ids found;
        for (const auto& option : options_.for_target(grace_)) {
            found.push_back(option.id);
        }
        return found;
    }

    template <typename Wish>
    [[nodiscard]] std::optional<Wish> only_wish() {
        const auto wishes = friends_->take_wishes();
        const auto* request = wishes.size() == 1
                                  ? std::get_if<land::FriendRequest>(&wishes.front())
                                  : nullptr;
        const auto* wish = request != nullptr ? std::get_if<Wish>(request) : nullptr;
        return wish != nullptr ? std::optional{*wish} : std::nullopt;
    }

    Target grace_{
        .abilities = {Ability::Person}, .metres_away = 2.0F, .player = kGrace, .name = "Grace"};
    OptionList options_;
    std::shared_ptr<FriendsLink> friends_ = std::make_shared<FriendsLink>();
    std::optional<PersonId> written_to_;
    std::pair<PersonId, std::string> reported_;
};

TEST_F(PeopleOptionsTest, AStrangerCanBeAskedOrBlocked) {
    show(land::OwnFriends{});
    EXPECT_EQ(ids(), (Ids{"ask-friend", "block", "report"}));
    EXPECT_TRUE(options_.act("ask-friend", grace_));
    EXPECT_EQ(only_wish<land::AskFriend>(), land::AskFriend{kGracesNumber});
    EXPECT_TRUE(options_.act("block", grace_));
    EXPECT_EQ(only_wish<land::BlockPerson>(), (land::BlockPerson{kGracesNumber, "Grace"}));
}

TEST_F(PeopleOptionsTest, ARequestCanBeAgreedToButNotMadeTwice) {
    show(land::FriendState::TheyAsked);
    EXPECT_EQ(ids(), (Ids{"agree-friend", "block", "report"}));
    EXPECT_TRUE(options_.act("agree-friend", grace_));
    EXPECT_EQ(only_wish<land::AskFriend>(), land::AskFriend{kGracesNumber});

    show(land::FriendState::YouAsked);
    EXPECT_EQ(ids(), (Ids{"block", "report"}));
}

TEST_F(PeopleOptionsTest, AFriendIsWrittenToAndNotBlockedByASlip) {
    show(land::FriendState::Friends);
    EXPECT_EQ(ids(), (Ids{"write", "report"}));
    EXPECT_TRUE(options_.act("write", grace_));
    EXPECT_EQ(written_to_, kGracesNumber);
}

TEST_F(PeopleOptionsTest, SomeoneWhoBecameAFriendMeanwhileIsNotBlocked) {
    show(land::FriendState::YouAsked);
    const auto open = options_.for_target(grace_);
    ASSERT_EQ(open.front().id, "block");
    show(land::FriendState::Friends);
    open.front().act(grace_);
    EXPECT_TRUE(friends_->take_wishes().empty());
}

TEST_F(PeopleOptionsTest, ABlockCanBeTakenBack) {
    land::OwnFriends all;
    all.blocked.push_back({kGracesNumber, "Grace"});
    show(all);
    EXPECT_EQ(ids(), (Ids{"unblock", "report"}));
    EXPECT_TRUE(options_.act("unblock", grace_));
    EXPECT_EQ(only_wish<land::UnblockPerson>(), land::UnblockPerson{kGracesNumber});
}

TEST_F(PeopleOptionsTest, AnyoneCanBeReportedWithoutAMessage) {
    show(land::OwnFriends{});
    EXPECT_TRUE(options_.act("report", grace_));
    EXPECT_EQ(reported_, std::pair(kGracesNumber, std::string{"Grace"}));
}

TEST_F(PeopleOptionsTest, NothingForGuestsOnEitherSide) {
    show(land::OwnFriends{}, true);
    EXPECT_EQ(ids(), Ids{});
    show(land::OwnFriends{});
    grace_.player = PlayerId{8};
    EXPECT_EQ(ids(), Ids{});
}

}  // namespace
}  // namespace vw::client
