#include "AccessFixture.hpp"

namespace vw::land {
namespace {

class AccessRulesTest : public AccessFixture {
protected:
    std::optional<Refusal> try_give(PersonId by, const Subject& to, ActionSet actions) {
        return run(access_rules_.give(by, parcel_, to, {actions, {}}, kNow));
    }

    std::optional<Refusal> try_ban(PersonId by, PersonId person) {
        return run(access_rules_.ban(by, parcel_, person, {}, kNow));
    }
};

TEST_F(AccessRulesTest, OnlyThoseWhoManageTheLandGiveRights) {
    EXPECT_EQ(try_give(kBob, kBob, {Action::Build}), Refusal::NotYours);
    EXPECT_EQ(run(access_rules_.give(kAnn, AreaId{999}, kBob, {}, kNow)), Refusal::NoSuchArea);
    EXPECT_EQ(try_give(kAnn, kBob, {Action::Build}), std::nullopt);
    EXPECT_TRUE(ask(kBob, Action::Build));
    EXPECT_EQ(try_give(kAnn, kBob, {}), std::nullopt);
    EXPECT_FALSE(ask(kBob, Action::Build));
}

TEST_F(AccessRulesTest, RightsGoToThoseWhoExist) {
    EXPECT_EQ(try_give(kAnn, PersonId{99}, {Action::Build}), Refusal::NoSuchPerson);
    EXPECT_EQ(try_give(kAnn, GroupMembers{GroupId{99}, {}}, {Action::Build}), Refusal::NoSuchGroup);
    EXPECT_EQ(try_give(kAnn, GroupMembers{found_group(kBob), RoleId{9}}, {Action::Build}),
              Refusal::NoSuchRole);
    EXPECT_EQ(try_give(kAnn, Neighbours{AreaId{99}}, {Action::Build}), Refusal::NoSuchArea);
    EXPECT_EQ(try_give(kAnn, Neighbours{city_}, {Action::Build}), std::nullopt);
}

TEST_F(AccessRulesTest, ManagersGiveOnlyWhatTheyHold) {
    ASSERT_EQ(try_give(kAnn, kBob, {Action::Build, Action::Transfer, Action::Manage}), std::nullopt);
    EXPECT_EQ(try_give(kBob, kCat, {Action::Build}), std::nullopt);
    EXPECT_EQ(try_give(kBob, kCat, {Action::Terraform}), Refusal::RightNotHeld);
    EXPECT_EQ(try_give(kBob, kCat, {Action::Transfer}), Refusal::RightNotHeld);
    EXPECT_EQ(try_give(kBob, kCat, {Action::Manage}), Refusal::RightNotHeld);
    EXPECT_EQ(try_give(kBob, kBob, {Action::Build}), Refusal::RightNotHeld) << "not to themselves";

    ASSERT_EQ(try_give(kAnn, kCat, {Action::Terraform}), std::nullopt);
    EXPECT_EQ(try_give(kBob, kCat, {}), Refusal::RightNotHeld) << "nor take what they do not hold";
}

TEST_F(AccessRulesTest, SomeRightsAreNeverForEveryone) {
    EXPECT_EQ(try_give(kAnn, Everyone{}, {Action::Enter, Action::Manage}), Refusal::TooWide);
    EXPECT_EQ(try_give(kAnn, Everyone{}, {Action::Transfer}), Refusal::TooWide);
    EXPECT_EQ(try_give(kAnn, Everyone{}, {Action::Build, Action::Copy}), std::nullopt);
}

TEST_F(AccessRulesTest, OwnersAndManagersCannotBeBannedByEachOther) {
    ASSERT_EQ(try_give(kAnn, kBob, {Action::Manage}), std::nullopt);
    ASSERT_EQ(try_give(kAnn, kCat, {Action::Manage}), std::nullopt);
    EXPECT_EQ(try_ban(kBob, kAnn), Refusal::RunsTheLand);
    EXPECT_EQ(try_ban(kBob, kCat), Refusal::RunsTheLand);
    EXPECT_EQ(try_ban(kAnn, kAnn), Refusal::RunsTheLand);
    EXPECT_EQ(try_ban(kBob, PersonId{99}), Refusal::NoSuchPerson);
    EXPECT_EQ(try_ban(kDan, kCat), Refusal::NotYours);
    EXPECT_EQ(try_ban(kBob, kDan), std::nullopt);
    EXPECT_FALSE(ask(kDan, Action::Enter));

    EXPECT_EQ(try_ban(kAnn, kBob), std::nullopt) << "the owner may ban a manager";
    EXPECT_EQ(run(access_rules_.unban(kBob, parcel_, kBob, kNow)), Refusal::NotYours);
    EXPECT_EQ(run(access_rules_.unban(kAnn, parcel_, kBob, kNow)), std::nullopt);
    EXPECT_EQ(run(access_rules_.unban(kAnn, parcel_, kBob, kNow)), Refusal::NotMember);
    EXPECT_TRUE(ask(kBob, Action::Manage));
}

TEST_F(AccessRulesTest, ListsHaveAnEnd) {
    AccessList full{.area = parcel_, .grants = {}, .bans = {}};
    for (std::uint64_t i = 0; i < AccessList::kMaxEntries; ++i) {
        full.bans.emplace(PersonId{1'000 + i}, Term{});
    }
    access_.apply({.put = {full}, .gone = {}});
    EXPECT_EQ(try_give(kAnn, kBob, {Action::Build}), Refusal::TooMany);
    EXPECT_EQ(try_ban(kAnn, kBob), Refusal::TooMany);
}

}  // namespace
}  // namespace vw::land
