#include <VWClientCore/Options/GiveOption.hpp>

#include <VWShared/Packets/Friends/VWFriendPresencePacket.hpp>
#include <VWShared/Packets/Friends/VWFriendsPacket.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace vw::client {
namespace {

constexpr PersonId kAnn{1};
constexpr PersonId kBob{2};
constexpr GroupId kClub{3};
constexpr AreaId kParcel{9};

class GiveOptionTest : public ::testing::Test {
protected:
    GiveOptionTest() {
        auto plan = std::make_shared<land::CityPlan>();
        plan->areas = {{.id = kParcel, .owner = 0}};
        plan->owners = {{.who = kClub, .name = "Club"}};
        target.land = LandNews{.facts = {.area = kParcel}, .city = std::move(plan)};
        target.land->facts.options.add(land::LandOption::Give);
    }

    Target target{.abilities = {Ability::Ground}};
    std::vector<Heir> heirs{{kAnn, "Ann"}, {kBob, "Bob"}, {kClub, "Club"}};
    std::optional<land::LandRequest> requested;
    Option give = GiveOption::make([this] { return heirs; },
                                   [this](const auto& wish) { requested = wish; });
};

TEST_F(GiveOptionTest, GivesOnlyAfterAWarning) {
    ASSERT_TRUE(give.applies(target));
    const auto people = give.steps(target);
    ASSERT_EQ(people.size(), 2U) << "the club has it already";
    EXPECT_EQ(people[1].name, "Bob");
    EXPECT_FALSE(people[1].act);
    EXPECT_FALSE(people[1].note.empty());

    const auto sure = people[1].steps(target);
    ASSERT_EQ(sure.size(), 2U);
    sure[0].act(target);
    EXPECT_FALSE(requested) << sure[0].name;
    sure[1].act(target);
    EXPECT_EQ(requested, land::LandRequest(land::GiveArea{.area = kParcel, .to = kBob}));
}

TEST_F(GiveOptionTest, IsThereOnlyWhenItLeadsSomewhere) {
    heirs = {{kClub, "Club"}};
    EXPECT_FALSE(give.applies(target)) << "nobody but its owner";
    heirs = {{kAnn, "Ann"}};
    EXPECT_TRUE(give.applies(target));
    target.land->facts.options = {};
    EXPECT_FALSE(give.applies(target)) << "the server does not allow it";
    target.land.reset();
    EXPECT_FALSE(give.applies(target));
}

TEST_F(GiveOptionTest, KnowsWhoMayGetLand) {
    FriendsView view;
    land::OwnFriends all;
    all.friends = {{kAnn, "Ann", land::FriendState::Friends, {}},
                   {PersonId{7}, "Cat", land::FriendState::TheyAsked, {}},
                   {kBob, "Bob", land::FriendState::Friends, {}}};
    view.friends(packets::VWFriendsPacket{std::move(all)});
    land::FriendPresence here;
    here.is_online = true;
    view.friends(packets::VWFriendPresencePacket{kBob, here});
    view.groups = {{kClub, "Club", land::RoleId::Member, false},
                   {GroupId{8}, "Others", land::RoleId::Member, true}};
    std::vector<std::string> names;
    for (const auto& heir : Heir::of(view)) {
        names.push_back(heir.name);
    }
    EXPECT_EQ(names, (std::vector<std::string>{"Bob", "Ann", "Club"}));
}

}  // namespace
}  // namespace vw::client
