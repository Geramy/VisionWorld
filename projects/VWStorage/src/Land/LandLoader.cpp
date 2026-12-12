#include <VWStorage/Land/LandLoader.hpp>

#include <VWStorage/Land/LandFormat.hpp>

#include <unordered_map>

namespace vw::storage {
namespace {

land::Term term_in(const Rows& rows, int row, int column) {
    return LandFormat::term_of(rows.is_null(row, column)
                                   ? std::nullopt
                                   : std::optional{rows.integer(row, column)});
}

land::ActionSet actions_in(const Rows& rows, int row, int column) {
    return land::ActionSet::from_bits(static_cast<std::uint8_t>(rows.integer(row, column)));
}

}  // namespace

void LandLoader::load(land::LandChanges& all) {
    load_cities(all.land);
    load_areas(all.land);
    load_access(all.access);
    load_regions(all.regions);
}

void LandLoader::load_cities(land::AreaChanges& all) {
    const auto rows = connection_.run(
        "SELECT city, x, z, name, founder, lowest_ground, highest_ground, highest_build, version, "
        "founded_on, founded_at, ground FROM cities");
    all.cities.put.reserve(static_cast<std::size_t>(rows.size()));
    for (int i = 0; i < rows.size(); ++i) {
        all.cities.put.push_back(
            {.id = rows.id<AreaId>(i, 0),
             .place = {.x = static_cast<std::int32_t>(rows.integer(i, 1)),
                       .z = static_cast<std::int32_t>(rows.integer(i, 2))},
             .name = rows.text(i, 3),
             .founder = rows.id<PersonId>(i, 4),
             .limits = {.lowest_ground_metres = rows.real(i, 5),
                        .highest_ground_metres = rows.real(i, 6),
                        .highest_build_metres = rows.real(i, 7)},
             .founded_on = rows.is_null(i, 9) ? std::nullopt : std::optional{rows.key(i, 9)},
             .founded_at = land::Time{land::Time::duration{rows.integer(i, 10)}},
             .ground = static_cast<std::uint16_t>(rows.integer(i, 11))});
        versions_.cities.know(rows.id<AreaId>(i, 0), rows.integer(i, 8));
    }
}

void LandLoader::load_areas(land::AreaChanges& all) {
    std::unordered_map<AreaId, land::CityPlace, land::KeyHash> places;
    for (const auto& city : all.cities.put) {
        places.emplace(city.id, city.place);
    }
    const auto rows = connection_.run(
        "SELECT area, city, owner_person, owner_group, tiles, is_road, offer_credits, "
        "offer_person, offer_group FROM areas");
    all.areas.put.reserve(static_cast<std::size_t>(rows.size()));
    for (int i = 0; i < rows.size(); ++i) {
        land::LandArea area{.id = rows.id<AreaId>(i, 0),
                            .city = rows.id<AreaId>(i, 1),
                            .place = places.at(rows.id<AreaId>(i, 1)),
                            .owner = LandFormat::owner_of(rows.optional_id<PersonId>(i, 2),
                                                          rows.optional_id<GroupId>(i, 3)),
                            .tiles = LandFormat::tiles_of(rows.bytes(i, 4)),
                            .is_road = rows.boolean(i, 5),
                            .offer = {}};
        if (!rows.is_null(i, 6)) {
            area.offer = {.credits = rows.integer(i, 6),
                          .buyer = LandFormat::owner_of(rows.optional_id<PersonId>(i, 7),
                                                        rows.optional_id<GroupId>(i, 8))};
        }
        all.areas.put.push_back(std::move(area));
    }
}

void LandLoader::load_access(land::Changes<land::AccessList>& all) {
    std::unordered_map<AreaId, std::size_t, land::KeyHash> index;
    const auto lists = connection_.run("SELECT area FROM access_lists");
    all.put.reserve(static_cast<std::size_t>(lists.size()));
    for (int i = 0; i < lists.size(); ++i) {
        index.emplace(lists.id<AreaId>(i, 0), all.put.size());
        all.put.push_back({.area = lists.id<AreaId>(i, 0), .grants = {}, .bans = {}});
    }
    const auto grants =
        connection_.run("SELECT area, subject_kind, subject, role, actions, until FROM grants");
    for (int i = 0; i < grants.size(); ++i) {
        const auto subject = LandFormat::subject_of({.kind = grants.integer(i, 1),
                                                     .subject = grants.integer(i, 2),
                                                     .role = grants.integer(i, 3)});
        all.put[index.at(grants.id<AreaId>(i, 0))].grants.emplace(
            subject,
            land::Grant{.actions = actions_in(grants, i, 4), .term = term_in(grants, i, 5)});
    }
    const auto bans = connection_.run("SELECT area, person, until FROM bans");
    for (int i = 0; i < bans.size(); ++i) {
        all.put[index.at(bans.id<AreaId>(i, 0))].bans.emplace(bans.id<PersonId>(i, 1),
                                                              term_in(bans, i, 2));
    }
}

void LandLoader::load_regions(land::Changes<land::Region>& all) {
    std::unordered_map<AreaId, std::size_t, land::KeyHash> index;
    const auto regions = connection_.run("SELECT region, kind, name, version FROM regions");
    for (int i = 0; i < regions.size(); ++i) {
        const auto id = regions.id<AreaId>(i, 0);
        index.emplace(id, all.put.size());
        all.put.push_back({.id = id,
                           .kind = static_cast<land::RegionKind>(regions.integer(i, 1)),
                           .name = regions.text(i, 2),
                           .members = {},
                           .invited = {}});
        versions_.regions.know(id, regions.integer(i, 3));
    }
    const auto members =
        connection_.run("SELECT region, member FROM region_members ORDER BY region, place");
    for (int i = 0; i < members.size(); ++i) {
        all.put[index.at(members.id<AreaId>(i, 0))].members.push_back(members.id<AreaId>(i, 1));
    }
    const auto invited =
        connection_.run("SELECT region, member FROM region_invitations ORDER BY region, place");
    for (int i = 0; i < invited.size(); ++i) {
        all.put[index.at(invited.id<AreaId>(i, 0))].invited.push_back(invited.id<AreaId>(i, 1));
    }
}

}  // namespace vw::storage
