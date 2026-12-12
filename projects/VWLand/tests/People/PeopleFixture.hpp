#pragma once

#include "../Areas/LandFixture.hpp"

#include <VWLand/People/FriendRules.hpp>
#include <VWLand/People/GroupRules.hpp>
#include <VWLand/People/PeopleRules.hpp>

namespace vw::land {

inline constexpr PersonId kDan{4};

/// Ann, Bob, Cat and Dan have accounts.
class PeopleFixture : public LandFixture {
protected:
    using LandFixture::run;

    void SetUp() override {
        for (const auto person : {kAnn, kBob, kCat, kDan}) {
            EXPECT_EQ(run(people_rules_.enrol(person)), std::nullopt);
        }
    }

    std::optional<Refusal> run(const Outcome<PeopleChanges>& outcome) {
        if (!outcome) {
            return outcome.refusal();
        }
        people_.apply(*outcome);
        return std::nullopt;
    }

    void make_friends(PersonId one, PersonId other) {
        EXPECT_EQ(run(friend_rules_.befriend(one, other)), std::nullopt);
        EXPECT_EQ(run(friend_rules_.befriend(other, one)), std::nullopt);
    }

    GroupId found_group(PersonId head) {
        EXPECT_EQ(run(group_rules_.found(head, "Group")), std::nullopt);
        return GroupId{ids_.last()};
    }

    void join(PersonId head, GroupId group, PersonId person) {
        EXPECT_EQ(run(group_rules_.invite(head, group, person)), std::nullopt);
        EXPECT_EQ(run(group_rules_.join(person, group)), std::nullopt);
    }

    RoleId add_role(PersonId head, GroupId group, const Role& role) {
        EXPECT_EQ(run(group_rules_.add_role(head, group, role)), std::nullopt);
        return RoleId{this->group(group).next_role - 1};
    }

    [[nodiscard]] const Group& group(GroupId id) const { return *people_.groups().find(id); }

    People people_;
    PeopleRules people_rules_{people_};
    FriendRules friend_rules_{people_};
    GroupRules group_rules_{people_, ids_};
};

}  // namespace vw::land
