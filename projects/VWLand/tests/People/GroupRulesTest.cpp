#include "PeopleFixture.hpp"

#include <string>

namespace vw::land {
namespace {

class GroupRulesTest : public PeopleFixture {
protected:
    void SetUp() override {
        PeopleFixture::SetUp();
        club_ = found_group(kAnn);
        join(kAnn, club_, kBob);
        join(kAnn, club_, kCat);
        manager_ = add_role(kAnn, club_, {"Manager", {Action::Enter, Action::Build}, true});
        ASSERT_EQ(run(group_rules_.assign(kAnn, club_, kBob, manager_)), std::nullopt);
    }

    GroupId club_{};
    RoleId manager_{};
};

TEST_F(GroupRulesTest, MembersAreInvitedAndAgree) {
    EXPECT_EQ(run(group_rules_.join(kDan, club_)), Refusal::NotInvited);
    EXPECT_EQ(run(group_rules_.invite(kCat, club_, kDan)), Refusal::NotYours);
    EXPECT_EQ(run(group_rules_.invite(kDan, club_, kDan)), Refusal::NotMember);
    EXPECT_EQ(run(group_rules_.invite(kBob, club_, PersonId{99})), Refusal::NoSuchPerson);
    EXPECT_EQ(run(group_rules_.invite(kBob, club_, kCat)), Refusal::AlreadyMember);
    EXPECT_EQ(run(group_rules_.invite(kBob, GroupId{99}, kDan)), Refusal::NoSuchGroup);
    ASSERT_EQ(run(group_rules_.invite(kBob, club_, kDan)), std::nullopt);
    EXPECT_EQ(group(club_).role_of(kDan), nullptr);
    ASSERT_EQ(run(group_rules_.join(kDan, club_)), std::nullopt);
    EXPECT_TRUE(group(club_).has_in_role(kDan, RoleId::Member));
}

TEST_F(GroupRulesTest, EveryoneIsFoundWithTheirGroups) {
    using Groups = std::set<GroupId>;
    EXPECT_EQ(people_.groups_of(kAnn), Groups{club_});
    EXPECT_TRUE(people_.groups_of(kDan).empty());
    ASSERT_EQ(run(group_rules_.invite(kAnn, club_, kDan)), std::nullopt);
    EXPECT_EQ(people_.groups_of(kDan), Groups{club_}) << "an invitation counts too";
    const auto second = found_group(kDan);
    EXPECT_EQ(people_.groups_of(kDan), (Groups{club_, second}));
    ASSERT_EQ(run(group_rules_.remove(kAnn, club_, kDan)), std::nullopt);
    EXPECT_EQ(people_.groups_of(kDan), Groups{second});
    ASSERT_EQ(run(group_rules_.dissolve(kDan, second)), std::nullopt);
    EXPECT_TRUE(people_.groups_of(kDan).empty());
}

TEST_F(GroupRulesTest, NobodyFoundsGroupsWithoutEnd) {
    for (std::size_t i = 0; i < Group::kMaxPerHead; ++i) {
        ASSERT_EQ(run(group_rules_.found(kDan, "Group")), std::nullopt);
    }
    EXPECT_EQ(run(group_rules_.found(kDan, "Group")), Refusal::TooMany);
    EXPECT_EQ(run(group_rules_.found(kBob, "Group")), std::nullopt);
}

TEST_F(GroupRulesTest, AnInvitationCanBeTakenBack) {
    ASSERT_EQ(run(group_rules_.invite(kAnn, club_, kDan)), std::nullopt);
    ASSERT_EQ(run(group_rules_.remove(kBob, club_, kDan)), std::nullopt);
    EXPECT_EQ(run(group_rules_.join(kDan, club_)), Refusal::NotInvited);
}

TEST_F(GroupRulesTest, ManagersCannotRaiseAnyoneAboveThemselves) {
    const auto shaper = add_role(kAnn, club_, {"Shaper", {Action::Terraform}, false});
    const auto builder = add_role(kAnn, club_, {"Builder", {Action::Build}, false});
    EXPECT_EQ(run(group_rules_.assign(kBob, club_, kCat, shaper)), Refusal::HeadsOnly);
    EXPECT_EQ(run(group_rules_.assign(kBob, club_, kCat, manager_)), Refusal::HeadsOnly);
    EXPECT_EQ(run(group_rules_.assign(kBob, club_, kCat, RoleId::Head)), Refusal::HeadsOnly);
    EXPECT_EQ(run(group_rules_.assign(kBob, club_, kBob, RoleId::Head)), Refusal::HeadsOnly);
    EXPECT_EQ(run(group_rules_.assign(kCat, club_, kCat, builder)), Refusal::NotYours);
    EXPECT_EQ(run(group_rules_.assign(kBob, club_, kCat, RoleId{77})), Refusal::NoSuchRole);
    EXPECT_EQ(run(group_rules_.assign(kBob, club_, kCat, builder)), std::nullopt);

    EXPECT_EQ(run(group_rules_.add_role(kBob, club_, {"Boss", ActionSet::all(), true})),
              Refusal::HeadsOnly);
    EXPECT_EQ(run(group_rules_.change_role(kBob, club_, manager_, {"M", ActionSet::all(), true})),
              Refusal::HeadsOnly);
}

TEST_F(GroupRulesTest, AnInvitationCanBeTurnedDown) {
    EXPECT_EQ(run(group_rules_.remove(kDan, club_, kDan)), Refusal::NotMember);
    ASSERT_EQ(run(group_rules_.invite(kAnn, club_, kDan)), std::nullopt);
    EXPECT_EQ(run(group_rules_.remove(kDan, club_, kDan)), std::nullopt);
    EXPECT_EQ(run(group_rules_.join(kDan, club_)), Refusal::NotInvited);
}

TEST_F(GroupRulesTest, HeadsAreNotRemovedByOthers) {
    EXPECT_EQ(run(group_rules_.remove(kBob, club_, kAnn)), Refusal::HeadsOnly);
    ASSERT_EQ(run(group_rules_.assign(kAnn, club_, kCat, RoleId::Head)), std::nullopt);
    EXPECT_EQ(run(group_rules_.remove(kCat, club_, kAnn)), Refusal::HeadsOnly);
    EXPECT_EQ(run(group_rules_.assign(kCat, club_, kAnn, RoleId::Member)), Refusal::HeadsOnly);
    EXPECT_EQ(run(group_rules_.assign(kAnn, club_, kAnn, RoleId::Member)), std::nullopt);
    EXPECT_FALSE(group(club_).is_head(kAnn));
}

TEST_F(GroupRulesTest, TheLastHeadStays) {
    EXPECT_EQ(run(group_rules_.remove(kAnn, club_, kAnn)), Refusal::LastHead);
    EXPECT_EQ(run(group_rules_.assign(kAnn, club_, kAnn, RoleId::Member)), Refusal::LastHead);
    EXPECT_EQ(run(group_rules_.remove(kCat, club_, kBob)), Refusal::NotYours);
    ASSERT_EQ(run(group_rules_.remove(kCat, club_, kCat)), std::nullopt) << "others may go";
    ASSERT_EQ(run(group_rules_.remove(kAnn, club_, kBob)), std::nullopt);
    ASSERT_EQ(run(group_rules_.remove(kAnn, club_, kAnn)), std::nullopt);
    EXPECT_FALSE(people_.exists(club_)) << "nobody is left";
}

TEST_F(GroupRulesTest, ARemovedRoleIsNeverUsedAgain) {
    EXPECT_EQ(run(group_rules_.remove_role(kAnn, club_, RoleId::Member)), Refusal::NoSuchRole);
    EXPECT_EQ(run(group_rules_.remove_role(kAnn, club_, RoleId::Head)), Refusal::NoSuchRole);
    ASSERT_EQ(run(group_rules_.remove_role(kAnn, club_, manager_)), std::nullopt);
    EXPECT_TRUE(group(club_).has_in_role(kBob, RoleId::Member));
    EXPECT_NE(add_role(kAnn, club_, {"New", {}, false}), manager_);
}

TEST_F(GroupRulesTest, RolesAreFewAndHaveNames) {
    EXPECT_EQ(run(group_rules_.add_role(kAnn, club_, {"", {}, false})), Refusal::BadName);
    EXPECT_EQ(run(group_rules_.change_role(kAnn, club_, RoleId::Head, {"H", {}, false})),
              Refusal::NoSuchRole);
    while (group(club_).roles.size() < Group::kMaxRoles) {
        add_role(kAnn, club_, {"More", {}, false});
    }
    EXPECT_EQ(run(group_rules_.add_role(kAnn, club_, {"Eleventh", {}, false})), Refusal::TooMany);
}

TEST_F(GroupRulesTest, OnlyHeadsDissolveAGroup) {
    EXPECT_EQ(run(group_rules_.dissolve(kBob, club_)), Refusal::HeadsOnly);
    EXPECT_EQ(run(group_rules_.dissolve(kAnn, club_)), std::nullopt);
    EXPECT_FALSE(people_.exists(club_));
}

}  // namespace
}  // namespace vw::land
