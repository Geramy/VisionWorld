#include <VWStorage/Land/PeopleWriter.hpp>

#include <VWShared/Avatar/LookWire.hpp>
#include <VWStorage/Land/LandFormat.hpp>

#include <vector>

namespace vw::storage {

void PeopleWriter::write(const land::PeopleChanges& changes) {
    for (const auto& person : changes.people.put) {
        write(person);
    }
    write(changes.identities);
    write(changes.devices);
    for (const auto& pair : changes.friendships.gone) {
        rows_.remove(versions_.friendships, pair,
                     "DELETE FROM friendships WHERE low = $1 AND high = $2 AND version = $3",
                     Parameters{pair.low, pair.high});
    }
    for (const auto& friendship : changes.friendships.put) {
        write(friendship);
    }
    write(changes.blocks);
    for (const auto id : changes.groups.gone) {
        rows_.remove(versions_.groups, id,
                     "DELETE FROM groups WHERE group_id = $1 AND version = $2", Parameters{id});
    }
    for (const auto& group : changes.groups.put) {
        write(group);
    }
    // Last, as friendships and groups must let go of them first.
    for (const auto id : changes.people.gone) {
        // What waits for them and has no copy still belongs to the friend who gave it.
        connection_.run("UPDATE gifts SET receiver = giver, is_back = true "
                        "WHERE receiver = $1 AND giver <> $1 AND is_moved",
                        Parameters{id});
        rows_.remove(versions_.people, id, "DELETE FROM people WHERE person = $1 AND version = $2",
                     Parameters{id});
    }
}

void PeopleWriter::write(const land::Person& person) {
    rows_.put(versions_.people, person.id,
              "INSERT INTO people (person, is_suspended, suspended_until, name, openness, look, "
              "has_hidden_things) VALUES ($1, $2, $3, $4, $5, $6, $7) RETURNING version",
              "UPDATE people SET is_suspended = $2, suspended_until = $3, name = $4, "
              "openness = $5, look = $6, has_hidden_things = $7, version = version + 1 "
              "WHERE person = $1 AND version = $8 RETURNING version",
              Parameters{person.id, person.suspended.has_value(),
                         LandFormat::column_of(person.suspended.value_or(land::Term{})),
                         person.name, person.openness,
                         person.look ? std::optional{avatar::LookWire::to_bytes(*person.look)} : std::nullopt,
                         person.has_hidden_things});
}

void PeopleWriter::write(const land::Changes<land::Identity>& identities) {
    for (const auto& proof : identities.gone) {
        connection_.run("DELETE FROM identities WHERE proof = $1", Parameters{proof.bytes});
    }
    for (const auto& identity : identities.put) {
        // Fails when another server already knows this key, or another key of the person.
        connection_.run("INSERT INTO identities (proof, person) VALUES ($1, $2)",
                        Parameters{identity.proof.bytes, identity.person});
    }
}

void PeopleWriter::write(const land::Changes<land::Device>& devices) {
    for (const auto& device : devices.gone) {
        connection_.run("DELETE FROM devices WHERE device = $1", Parameters{device});
    }
    for (const auto& device : devices.put) {
        connection_.run("INSERT INTO devices (device, person, last_seen) VALUES ($1, $2, $3) "
                        "ON CONFLICT (device) DO UPDATE SET person = excluded.person, "
                        "last_seen = excluded.last_seen",
                        Parameters{device.device, device.person,
                                   device.last_seen.time_since_epoch().count()});
    }
}

void PeopleWriter::write(const land::Friendship& friendship) {
    rows_.put(versions_.friendships, friendship.people,
              "INSERT INTO friendships (low, high, asked_by, is_accepted, low_shows, high_shows) "
              "VALUES ($1, $2, $3, $4, $5, $6) RETURNING version",
              "UPDATE friendships SET asked_by = $3, is_accepted = $4, low_shows = $5, "
              "high_shows = $6, version = nextval('friendship_versions') "
              "WHERE low = $1 AND high = $2 AND version = $7 RETURNING version",
              Parameters{friendship.people.low, friendship.people.high, friendship.asked_by,
                         friendship.is_accepted, friendship.low_shows, friendship.high_shows});
}

void PeopleWriter::write(const land::Changes<land::Block>& blocks) {
    for (const auto& who : blocks.gone) {
        connection_.run("DELETE FROM blocks WHERE person = $1 AND blocked = $2",
                        Parameters{who.by, who.whom});
    }
    for (const auto& block : blocks.put) {
        connection_.run("INSERT INTO blocks (person, blocked, name) VALUES ($1, $2, $3) "
                        "ON CONFLICT (person, blocked) DO UPDATE SET name = excluded.name",
                        Parameters{block.who.by, block.who.whom, block.name});
    }
}

void PeopleWriter::write(const land::Group& group) {
    rows_.put(versions_.groups, group.id,
              "INSERT INTO groups (group_id, name, next_role, next_joined) "
              "VALUES ($1, $2, $3, $4) RETURNING version",
              "UPDATE groups SET name = $2, next_role = $3, next_joined = $4, "
              "version = version + 1 WHERE group_id = $1 AND version = $5 RETURNING version",
              Parameters{group.id, group.name, group.next_role, group.next_joined});
    for (const auto* sql : {"DELETE FROM group_invitations WHERE group_id = $1",
                            "DELETE FROM group_members WHERE group_id = $1",
                            "DELETE FROM group_roles WHERE group_id = $1"}) {
        connection_.run(sql, Parameters{group.id});
    }
    for (const auto& [id, role] : group.roles) {
        connection_.run(
            "INSERT INTO group_roles (group_id, role, name, on_group_land, manages_members) "
            "VALUES ($1, $2, $3, $4, $5)",
            Parameters{group.id, id, role.name, role.on_group_land.bits(), role.manages_members});
    }
    write_members(group);
}

void PeopleWriter::write_members(const land::Group& group) {
    std::vector<PersonId> people;
    std::vector<land::RoleId> roles;
    std::vector<std::uint32_t> joined;
    for (const auto& [person, membership] : group.members) {
        people.push_back(person);
        roles.push_back(membership.role);
        joined.push_back(membership.joined);
    }
    connection_.run(
        "INSERT INTO group_members (group_id, person, role, joined) "
        "SELECT $1, * FROM unnest($2::bigint[], $3::bigint[], $4::bigint[])",
        Parameters{group.id, people, roles, joined});
    connection_.run(
        "INSERT INTO group_invitations (group_id, person) SELECT $1, * FROM unnest($2::bigint[])",
        Parameters{group.id, std::vector<PersonId>{group.invited.begin(), group.invited.end()}});
}

}  // namespace vw::storage
