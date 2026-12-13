#include <VWClientCore/Ownership/Visitors.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using land::Action;

constexpr AreaId kLand{5};
constexpr PersonId kAnn{1};

land::LandAccess open_land() {
    return {.area = kLand,
            .given = {{land::Everyone{}, {{Action::Enter}, {}}, ""}},
            .bans = {}};
}

land::LandAccess made(land::LandAccess access, Visitors wanted) {
    for (const auto& request : requests_for(access, wanted)) {
        access = after(request, access, "");
    }
    return access;
}

TEST(VisitorsTest, EveryChoiceLeadsToEveryOther) {
    for (const auto from : {Visitors::Everyone, Visitors::Friends, Visitors::Nobody}) {
        const auto before = made(open_land(), from);
        ASSERT_EQ(visitors_of(before), from);
        EXPECT_TRUE(requests_for(before, from).empty()) << "it is so already";
        for (const auto to : {Visitors::Everyone, Visitors::Friends, Visitors::Nobody}) {
            EXPECT_EQ(visitors_of(made(before, to)), to);
        }
    }
}

TEST(VisitorsTest, FriendsAreLetInBeforeOthersAreKeptOut) {
    const auto requests = requests_for(open_land(), Visitors::Friends);
    ASSERT_EQ(requests.size(), 2U);
    EXPECT_EQ(requests[0],
              (land::GiveRight{kLand, land::OwnersFriends{}, {{Action::Enter}, {}}}));
    EXPECT_EQ(requests[1], (land::GiveRight{kLand, land::Everyone{}, {}}));
}

TEST(VisitorsTest, KeepsOtherRights) {
    auto access = open_land();
    access.given.push_back({land::OwnersFriends{}, {{Action::Build}, {}}, ""});
    access.given.push_back({kAnn, {{Action::Enter, Action::Manage}, {}}, "Ann"});
    const auto closed = made(access, Visitors::Friends);
    ASSERT_EQ(closed.given.size(), 2U);
    EXPECT_EQ(closed.given[0].grant.actions, (land::ActionSet{Action::Enter, Action::Build}));
    EXPECT_EQ(closed.given[1], access.given[2]) << "who has a right of their own keeps it";
}

TEST(VisitorsTest, ChangesWhatOnePersonMayDo) {
    const land::GiveRight in{kLand, kAnn, {{Action::Enter}, {}}};
    const auto with_ann = after(in, open_land(), "Ann");
    ASSERT_EQ(with_ann.given.size(), 2U);
    EXPECT_EQ(with_ann.given[1].name, "Ann");

    const land::GiveRight more{kLand, kAnn, {{Action::Enter, Action::Manage}, {}}};
    const auto trusted = after(more, with_ann, "");
    EXPECT_EQ(trusted.given[1].name, "Ann");
    EXPECT_EQ(trusted.given[1].grant, more.grant);
    EXPECT_EQ(after({kLand, kAnn, {}}, trusted, ""), open_land());
}

}  // namespace
}  // namespace vw::client
