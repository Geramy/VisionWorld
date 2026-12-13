#include "../World/Cities.hpp"

#include <VWClientCore/Waypoints/LandWaypoints.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

constexpr AreaId kCity{7};
constexpr GroupId kClub{3};
const wire::WorldPosition kElsewhere = kCities.place(0, 0, {1, 0, 1});

class LandWaypointsTest : public testing::Test {
protected:
    static land::OwnArea area(AreaId id, const land::TileSet& tiles) {
        return {.area = id, .city = kCity, .place = kCities.at(2, -1), .group = std::nullopt, .tiles = tiles};
    }
};

TEST_F(LandWaypointsTest, NamesWhatTheyLeadTo) {
    auto club = area(AreaId{9}, land::TileSet::rectangle({.x = 0, .z = 0}, 2, 2));
    club.group = kClub;
    const std::vector areas{area(kCity, land::TileSet::whole_city()),
                            area(AreaId{8}, land::TileSet::rectangle({.x = 0, .z = 0}, 2, 2)), club};
    const std::vector<land::OwnGroup> groups{{.group = kClub, .name = "River club"}};

    const auto known = LandWaypoints::to(areas, groups, {{areas[0].place, "Riverside"}}, kElsewhere);
    ASSERT_EQ(known.size(), 3U);
    EXPECT_EQ(known[0].name, "Riverside");
    EXPECT_EQ(known[0].id, (Waypoint::Id{WaypointKind::City, 7}));
    EXPECT_EQ(known[1].name, "Your land");
    EXPECT_EQ(known[1].id, (Waypoint::Id{WaypointKind::Land, 8}));
    EXPECT_EQ(known[2].name, "River club");
    EXPECT_EQ(known[2].id, (Waypoint::Id{WaypointKind::Group, 9}));

    const auto unknown = LandWaypoints::to(areas, {}, {}, kElsewhere);
    EXPECT_EQ(unknown[0].name, "Your city");
    EXPECT_EQ(unknown[2].name, "Your group");
}

TEST_F(LandWaypointsTest, LieOnTheLandItself) {
    // Two long arms around an empty middle.
    const auto bent = land::TileSet::rectangle({.x = 0, .z = 0}, 20, 2) |
                      land::TileSet::rectangle({.x = 0, .z = 0}, 2, 20);
    const std::vector areas{area(AreaId{8}, bent)};
    const auto waypoints = LandWaypoints::to(areas, {}, {}, kElsewhere);
    ASSERT_EQ(waypoints.size(), 1U);
    const auto tile = things::CityFrame{kCities.at(2, -1)}.tile_under(waypoints[0].place);
    ASSERT_TRUE(tile);
    EXPECT_TRUE(bent.contains(*tile));
}

TEST_F(LandWaypointsTest, AreGoneWhereThePlayerStands) {
    const auto corner = land::TileSet::rectangle({.x = 0, .z = 0}, 2, 2);
    const std::vector areas{area(kCity, land::TileSet::whole_city() - corner), area(AreaId{8}, corner),
                            area(AreaId{9}, {})};
    const auto count_from = [&](float x, float z) {
        return LandWaypoints::to(areas, {}, {}, kCities.place(2, -1, {x, 0, z})).size();
    };
    EXPECT_EQ(count_from(1'000, 1'000), 1U);
    EXPECT_EQ(count_from(10, 10), 1U);
    EXPECT_EQ(LandWaypoints::to(areas, {}, {}, kCities.place(2, 0, {512, 0, 1})).size(), 2U);
}

}  // namespace
}  // namespace vw::client
