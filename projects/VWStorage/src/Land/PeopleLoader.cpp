#include <VWStorage/Land/PeopleLoader.hpp>

#include <VWShared/Avatar/LookWire.hpp>
#include <VWStorage/Land/LandFormat.hpp>

#include <chrono>
#include <unordered_map>

namespace vw::storage {

void PeopleLoader::load(land::PeopleChanges& all) {
    load_people(all.people);
    load_identities(all.identities);
    load_devices(all.devices);
    load_friendships(all.friendships);
    load_blocks(all.blocks);
    load_groups(all.groups);
}

void PeopleLoader::load_people(land::Changes<land::Person>& all) {
    const auto rows =
        connection_.run("SELECT person, is_suspended, suspended_until, version, name, "
                        "openness, look, has_hidden_things FROM people");
    all.put.reserve(static_cast<std::size_t>(rows.size()));
    for (int i = 0; i < rows.size(); ++i) {
        land::Person person{.id = rows.id<PersonId>(i, 0), .name = rows.text(i, 4), .suspended = {}};
        if (rows.boolean(i, 1)) {
            person.suspended = LandFormat::term_of(
                rows.is_null(i, 2) ? std::nullopt : std::optional{rows.integer(i, 2)});
        }
        person.openness = rows.id<land::Openness>(i, 5);
        // An older app may have stored what no longer exists.
        person.look = rows.is_null(i, 6) ? std::nullopt : avatar::LookWire::from_bytes(rows.bytes(i, 6));
        person.has_hidden_things = rows.boolean(i, 7);
        all.put.push_back(person);
        versions_.people.know(person.id, rows.integer(i, 3));
    }
}

void PeopleLoader::load_identities(land::Changes<land::Identity>& all) {
    const auto rows = connection_.run("SELECT proof, person FROM identities");
    all.put.reserve(static_cast<std::size_t>(rows.size()));
    for (int i = 0; i < rows.size(); ++i) {
        all.put.push_back({.proof = {rows.key(i, 0)}, .person = rows.id<PersonId>(i, 1)});
    }
}

void PeopleLoader::load_devices(land::Changes<land::Device>& all) {
    const auto rows = connection_.run("SELECT device, person, last_seen FROM devices");
    all.put.reserve(static_cast<std::size_t>(rows.size()));
    for (int i = 0; i < rows.size(); ++i) {
        all.put.push_back({.device = rows.key(i, 0),
                           .person = rows.id<PersonId>(i, 1),
                           .last_seen = land::Time{std::chrono::seconds{rows.integer(i, 2)}}});
    }
}

void PeopleLoader::load_friendships(land::Changes<land::Friendship>& all) {
    const auto rows =
        connection_.run("SELECT low, high, asked_by, is_accepted, version, low_shows, "
                        "high_shows FROM friendships");
    all.put.reserve(static_cast<std::size_t>(rows.size()));
    for (int i = 0; i < rows.size(); ++i) {
        const land::FriendPair pair{.low = rows.id<PersonId>(i, 0), .high = rows.id<PersonId>(i, 1)};
        all.put.push_back({.people = pair,
                           .asked_by = rows.id<PersonId>(i, 2),
                           .is_accepted = rows.boolean(i, 3),
                           .low_shows = rows.optional_id<land::Openness>(i, 5),
                           .high_shows = rows.optional_id<land::Openness>(i, 6)});
        versions_.friendships.know(pair, rows.integer(i, 4));
    }
}

void PeopleLoader::load_blocks(land::Changes<land::Block>& all) {
    const auto rows = connection_.run("SELECT person, blocked, name FROM blocks");
    all.put.reserve(static_cast<std::size_t>(rows.size()));
    for (int i = 0; i < rows.size(); ++i) {
        all.put.push_back({.who = {.by = rows.id<PersonId>(i, 0), .whom = rows.id<PersonId>(i, 1)},
                           .name = rows.text(i, 2)});
    }
}

void PeopleLoader::load_groups(land::Changes<land::Group>& all) {
    std::unordered_map<GroupId, std::size_t, land::KeyHash> index;
    const auto groups =
        connection_.run("SELECT group_id, name, next_role, next_joined, version FROM groups");
    for (int i = 0; i < groups.size(); ++i) {
        land::Group group;
        group.id = groups.id<GroupId>(i, 0);
        group.name = groups.text(i, 1);
        group.next_role = groups.id<std::uint32_t>(i, 2);
        group.next_joined = groups.id<std::uint32_t>(i, 3);
        index.emplace(group.id, all.put.size());
        versions_.groups.know(group.id, groups.integer(i, 4));
        all.put.push_back(std::move(group));
    }
    const auto group_in = [&](const Rows& rows, int row) -> land::Group& {
        return all.put[index.at(rows.id<GroupId>(row, 0))];
    };
    const auto roles = connection_.run(
        "SELECT group_id, role, name, on_group_land, manages_members FROM group_roles");
    for (int i = 0; i < roles.size(); ++i) {
        group_in(roles, i).roles.emplace(
            roles.id<land::RoleId>(i, 1),
            land::Role{.name = roles.text(i, 2),
                       .on_group_land = land::ActionSet::from_bits(roles.id<std::uint8_t>(i, 3)),
                       .manages_members = roles.boolean(i, 4)});
    }
    const auto members = connection_.run("SELECT group_id, person, role, joined FROM group_members");
    for (int i = 0; i < members.size(); ++i) {
        group_in(members, i).members.emplace(
            members.id<PersonId>(i, 1),
            land::Membership{.role = members.id<land::RoleId>(i, 2),
                             .joined = members.id<std::uint32_t>(i, 3)});
    }
    const auto invited = connection_.run("SELECT group_id, person FROM group_invitations");
    for (int i = 0; i < invited.size(); ++i) {
        group_in(invited, i).invited.insert(invited.id<PersonId>(i, 1));
    }
}

}  // namespace vw::storage
