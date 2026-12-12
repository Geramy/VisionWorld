#pragma once

#include <VWLand/People/FriendPair.hpp>
#include <VWShared/Core/Ids.hpp>
#include <VWStorage/Land/VersionTable.hpp>

namespace vw::storage {

/// The versions of everything that two servers could change at once. A city stands
/// for its areas and the rights on them, a group for its roles and members.
struct RowVersions {
    void forget_plans() {
        cities.forget_plans();
        regions.forget_plans();
        people.forget_plans();
        groups.forget_plans();
        friendships.forget_plans();
    }

    void carry_out_plans() {
        cities.carry_out_plans();
        regions.carry_out_plans();
        people.carry_out_plans();
        groups.carry_out_plans();
        friendships.carry_out_plans();
    }

    VersionTable<AreaId> cities;
    VersionTable<AreaId> regions;
    VersionTable<PersonId> people;
    VersionTable<GroupId> groups;
    VersionTable<land::FriendPair> friendships;
};

}  // namespace vw::storage
