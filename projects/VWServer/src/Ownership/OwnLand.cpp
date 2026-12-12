#include <VWServer/Ownership/OwnLand.hpp>

#include <algorithm>

namespace vw::server {

std::vector<land::OwnArea> OwnLand::areas_of(PersonId person, const land::LandBooks& books) {
    std::vector<land::OwnArea> all;
    const auto add = [&](const land::LandOwner& owner, std::optional<GroupId> group) {
        for (const auto id : books.land.owned_by(owner)) {
            if (all.size() == kMaxAreas) {
                return;
            }
            const auto& area = *books.land.areas().find(id);
            all.push_back({.area = id,
                           .city = area.city,
                           .place = area.place,
                           .group = group,
                           .tiles = area.tiles});
        }
    };
    add(person, std::nullopt);
    for (const auto& group : groups_of(person, books)) {
        if (!group.is_invitation) {
            add(group.group, group.group);
        }
    }
    return all;
}

std::vector<land::OwnGroup> OwnLand::groups_of(PersonId person, const land::LandBooks& books) {
    std::vector<land::OwnGroup> all;
    for (const auto id : books.people.groups_of(person)) {
        const auto& group = *books.people.groups().find(id);
        const auto member = group.members.find(person);
        const auto is_member = member != group.members.end();
        all.push_back({.group = id,
                       .name = group.name,
                       .role = is_member ? member->second.role : land::RoleId::Member,
                       .is_invitation = !is_member});
    }
    std::ranges::stable_partition(all, [](const auto& group) { return !group.is_invitation; });
    return all;
}

}  // namespace vw::server
