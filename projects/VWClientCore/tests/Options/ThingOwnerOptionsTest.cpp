#include <VWClientCore/Options/ThingOwnerOptions.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <vector>

namespace vw::client {
namespace {

using Names = std::vector<std::string>;

class ThingOwnerOptionsTest : public testing::Test {
protected:
    static constexpr PersonId kGrace{70};

    ThingOwnerOptionsTest() {
        options_.add(Ability::Thing, {.id = "own", .name = "Move", .place = OptionPlace::Owner});
        ThingOwnerOptions::add(options_, std::make_shared<FriendDeeds>(friends_),
                               [this](const Target& target) { reported_ = target.thing; });
    }

    void show(land::OwnFriends all, bool is_guest = false) {
        auto view = std::make_shared<FriendsView>();
        view->friends(packets::VWFriendsPacket{std::move(all)});
        view->is_guest = is_guest;
        friends_->show(std::move(view));
    }
    [[nodiscard]] Names names() const {
        Names found;
        for (const auto& option : options_.for_target(bench_)) {
            found.push_back(option.name);
        }
        return found;
    }

    /// Grace built it, and is nowhere near.
    Target bench_{.abilities = {Ability::Thing}, .thing = ThingId{9}, .owner = kGrace,
                  .owner_name = "Grace"};
    OptionList options_;
    std::shared_ptr<FriendsLink> friends_ = std::make_shared<FriendsLink>();
    ThingId reported_{};
};

TEST_F(ThingOwnerOptionsTest, EveryoneCanReportItAndBlockItsOwner) {
    show({});
    EXPECT_EQ(names(), (Names{"Move", "Report", "Block Grace"}));
    EXPECT_TRUE(options_.act("thing-report", bench_));
    EXPECT_EQ(reported_, ThingId{9});
    EXPECT_TRUE(options_.act("thing-block", bench_));
    const auto wishes = friends_->take_wishes();
    ASSERT_EQ(wishes.size(), 1U);
    EXPECT_EQ(std::get<land::BlockPerson>(std::get<land::FriendRequest>(wishes.front())),
              (land::BlockPerson{kGrace, "Grace"}));

    bench_.owner_name.clear();
    EXPECT_EQ(names(), (Names{"Move", "Report", "Block the owner"}));
}

TEST_F(ThingOwnerOptionsTest, NotTheirOwnAndNotForGuests) {
    show({}, true);
    EXPECT_EQ(names(), Names{"Move"});
    show({});
    bench_.is_own_thing = true;
    EXPECT_EQ(names(), Names{"Move"});
}

TEST_F(ThingOwnerOptionsTest, FriendsAndThoseWhoAreBlockedCanBeReported) {
    land::OwnFriends all;
    all.friends.push_back({kGrace, "Grace", land::FriendState::Friends, {}});
    show(all);
    EXPECT_EQ(names(), (Names{"Move", "Report"}));
    all.friends.clear();
    all.blocked.push_back({kGrace, "Grace"});
    show(all);
    EXPECT_EQ(names(), (Names{"Move", "Report"}));
}

}  // namespace
}  // namespace vw::client
