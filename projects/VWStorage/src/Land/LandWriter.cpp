#include <VWStorage/Land/LandWriter.hpp>

#include <VWStorage/Land/LandFormat.hpp>
#include <VWShared/Land/CityPlacing.hpp>
#include <VWStorage/Things/ThingWriter.hpp>

#include <algorithm>
#include <optional>
#include <vector>

namespace vw::storage {
void LandWriter::write(const land::LandChanges& changes) {
    ThingWriter things{connection_};
    things.take_away(changes);
    write_cities(changes);
    if (!changes.land.areas.gone.empty()) {
        connection_.run("DELETE FROM areas WHERE area = ANY($1::bigint[])",
                        Parameters{changes.land.areas.gone});
    }
    for (const auto& area : changes.land.areas.put) {
        write(area);
    }
    if (!changes.access.gone.empty()) {
        connection_.run("DELETE FROM access_lists WHERE area = ANY($1::bigint[])",
                        Parameters{changes.access.gone});
    }
    for (const auto& list : changes.access.put) {
        write(list);
    }
    write(changes.regions);
    things.put(changes);
}

std::set<AreaId> LandWriter::touched_cities(const land::LandChanges& changes) {
    std::set<AreaId> cities{changes.land.cities.gone.begin(), changes.land.cities.gone.end()};
    for (const auto& city : changes.land.cities.put) {
        cities.insert(city.id);
    }
    std::set<AreaId> elsewhere{changes.land.areas.gone.begin(), changes.land.areas.gone.end()};
    elsewhere.insert(changes.access.gone.begin(), changes.access.gone.end());
    for (const auto& list : changes.access.put) {
        elsewhere.insert(list.area);
    }
    for (const auto& area : changes.land.areas.put) {
        cities.insert(area.city);
        elsewhere.erase(area.id);
    }
    if (!elsewhere.empty()) {
        const auto found =
            connection_.run("SELECT city FROM areas WHERE area = ANY($1::bigint[])",
                            Parameters{std::vector<AreaId>{elsewhere.begin(), elsewhere.end()}});
        if (static_cast<std::size_t>(found.size()) != elsewhere.size()) {
            throw DatabaseError{DatabaseError::Kind::Overtaken, "Another server removed the area"};
        }
        for (int i = 0; i < found.size(); ++i) {
            cities.insert(found.id<AreaId>(i, 0));
        }
    }
    for (const auto& placed : changes.things.put) {
        cities.insert(placed.city);
    }
    // Those of people who are removed went with them, so the table cannot say where they were.
    for (const auto& placed : changes.things_before) {
        cities.insert(placed.city);
    }
    return cities;
}

void LandWriter::write_cities(const land::LandChanges& changes) {
    // In the order of their ids, so that two servers never wait for each other.
    for (const auto id : touched_cities(changes)) {
        if (std::ranges::find(changes.land.cities.gone, id) != changes.land.cities.gone.end()) {
            rows_.remove(versions_.cities, id,
                         "DELETE FROM cities WHERE city = $1 AND version = $2", Parameters{id});
            continue;
        }
        const auto& cities = changes.land.cities.put;
        const auto city = std::ranges::find(cities, id, &land::City::id);
        if (city == cities.end()) {
            rows_.touch(versions_.cities, id,
                        "UPDATE cities SET version = version + 1 WHERE city = $1 AND version = $2 "
                        "RETURNING version");
            continue;
        }
        if (!versions_.cities.of(id)) {
            // A person has one free city, also when they ask two servers at once.
            rows_.touch(versions_.people, city->founder,
                        "UPDATE people SET version = version + 1 WHERE person = $1 "
                        "AND version = $2 RETURNING version");
            expect_free(city->place);
        }
        rows_.put(versions_.cities, id,
                  "INSERT INTO cities (city, name, founder, lowest_ground, highest_ground, "
                  "highest_build, founded_on, founded_at, ground, middle_x, middle_y, middle_z, "
                  "ahead_x, ahead_y, ahead_z) VALUES ($1, $2, $3, $4, $5, $6, $7, $8, $9, $10, "
                  "$11, $12, $13, $14, $15) RETURNING version",
                  "UPDATE cities SET name = $2, founder = $3, lowest_ground = $4, "
                  "highest_ground = $5, highest_build = $6, founded_on = $7, founded_at = $8, "
                  "ground = $9, middle_x = $10, middle_y = $11, middle_z = $12, ahead_x = $13, "
                  "ahead_y = $14, ahead_z = $15, version = version + 1 WHERE city = $1 "
                  "AND version = $16 RETURNING version",
                  Parameters{id, city->name, city->founder, city->limits.lowest_ground_metres,
                             city->limits.highest_ground_metres, city->limits.highest_build_metres,
                             city->founded_on, city->founded_at.time_since_epoch().count(),
                             static_cast<std::int64_t>(city->ground), city->place.middle.x,
                             city->place.middle.y, city->place.middle.z, city->place.ahead.x,
                             city->place.ahead.y, city->place.ahead.z});
    }
}

void LandWriter::expect_free(const land::CityPlace& place) {
    // Nobody else may found a city between this look and the end of the transaction.
    constexpr std::int64_t kFounding = 0x43'49'54'59;
    connection_.run("SELECT pg_advisory_xact_lock($1::bigint)", Parameters{kFounding});
    const auto& middle = place.middle;
    constexpr auto kReach = static_cast<std::int64_t>(land::CityPlacing::kReachMetres *
                                                      globe::Place::kStepsPerMetre);
    const auto rows = connection_.run(
        "SELECT middle_x, middle_y, middle_z, ahead_x, ahead_y, ahead_z FROM cities "
        "WHERE middle_x BETWEEN $1 - $4::bigint AND $1 + $4 AND middle_y BETWEEN $2 - $4 AND $2 + $4 "
        "AND middle_z BETWEEN $3 - $4 AND $3 + $4",
        Parameters{middle.x, middle.y, middle.z, kReach});
    for (int i = 0; i < rows.size(); ++i) {
        if (land::CityPlacing::overlap(place, LandFormat::city_place(rows, i, 0))) {
            throw DatabaseError{DatabaseError::Kind::Overtaken, "Another server gave this land away"};
        }
    }
}

void LandWriter::write(const land::LandArea& area) {
    std::optional<land::LandOwner> buyer;
    if (area.offer) {
        buyer = area.offer->buyer;
    }
    connection_.run(
        "INSERT INTO areas (area, city, owner_person, owner_group, tiles, is_road, offer_credits, "
        "offer_person, offer_group) VALUES ($1, $2, $3, $4, $5, $6, $7, $8, $9) "
        "ON CONFLICT (area) DO UPDATE SET city = excluded.city, "
        "owner_person = excluded.owner_person, owner_group = excluded.owner_group, "
        "tiles = excluded.tiles, is_road = excluded.is_road, "
        "offer_credits = excluded.offer_credits, offer_person = excluded.offer_person, "
        "offer_group = excluded.offer_group",
        Parameters{area.id, area.city, LandFormat::column_of<PersonId>(area.owner),
                   LandFormat::column_of<GroupId>(area.owner),
                   ByteView{LandFormat::bytes_of(area.tiles)}, area.is_road,
                   area.offer ? std::optional{area.offer->credits} : std::nullopt,
                   LandFormat::column_of<PersonId>(buyer), LandFormat::column_of<GroupId>(buyer)});
}

void LandWriter::write(const land::AccessList& list) {
    connection_.run("DELETE FROM access_lists WHERE area = $1", Parameters{list.area});
    connection_.run("INSERT INTO access_lists (area) VALUES ($1)", Parameters{list.area});

    std::vector<std::int64_t> kinds;
    std::vector<std::int64_t> subjects;
    std::vector<std::int64_t> roles;
    std::vector<std::int64_t> actions;
    std::vector<std::optional<std::int64_t>> ends;
    for (const auto& [subject, grant] : list.grants) {
        const auto row = LandFormat::row_of(subject);
        kinds.push_back(row.kind);
        subjects.push_back(row.subject);
        roles.push_back(row.role);
        actions.push_back(grant.actions.bits());
        ends.push_back(LandFormat::column_of(grant.term));
    }
    connection_.run(
        "INSERT INTO grants (area, subject_kind, subject, role, actions, until) "
        "SELECT $1, * FROM unnest($2::smallint[], $3::bigint[], $4::bigint[], $5::smallint[], "
        "$6::bigint[])",
        Parameters{list.area, kinds, subjects, roles, actions, ends});

    std::vector<PersonId> people;
    ends.clear();
    for (const auto& [person, term] : list.bans) {
        people.push_back(person);
        ends.push_back(LandFormat::column_of(term));
    }
    connection_.run(
        "INSERT INTO bans (area, person, until) "
        "SELECT $1, * FROM unnest($2::bigint[], $3::bigint[])",
        Parameters{list.area, people, ends});
}

void LandWriter::write(const land::Changes<land::Region>& regions) {
    std::vector<AreaId> touched = regions.gone;
    for (const auto& region : regions.put) {
        touched.push_back(region.id);
    }
    if (touched.empty()) {
        return;
    }
    for (const auto id : regions.gone) {
        rows_.remove(versions_.regions, id,
                     "DELETE FROM regions WHERE region = $1 AND version = $2", Parameters{id});
    }
    for (const auto& region : regions.put) {
        rows_.put(versions_.regions, region.id,
                  "INSERT INTO regions (region, kind, name) VALUES ($1, $2, $3) "
                  "RETURNING version",
                  "UPDATE regions SET kind = $2, name = $3, version = version + 1 "
                  "WHERE region = $1 AND version = $4 RETURNING version",
                  Parameters{region.id, region.kind, region.name});
    }
    // All old members first, as one may move from one region to the next.
    connection_.run("DELETE FROM region_members WHERE region = ANY($1::bigint[])",
                    Parameters{touched});
    connection_.run("DELETE FROM region_invitations WHERE region = ANY($1::bigint[])",
                    Parameters{touched});
    for (const auto& region : regions.put) {
        connection_.run(
            "INSERT INTO region_members (region, member, place) "
            "SELECT $1, * FROM unnest($2::bigint[]) WITH ORDINALITY",
            Parameters{region.id, region.members});
        connection_.run(
            "INSERT INTO region_invitations (region, member, place) "
            "SELECT $1, * FROM unnest($2::bigint[]) WITH ORDINALITY",
            Parameters{region.id, region.invited});
    }
}

}  // namespace vw::storage
