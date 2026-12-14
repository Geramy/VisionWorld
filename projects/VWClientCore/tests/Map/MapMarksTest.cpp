#include <VWClientCore/Map/MapMarks.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <vector>

namespace vw::client {
namespace {

AvatarPose person_at(float x, float z) {
    AvatarPose pose;
    pose.offset = wire::Vec3{x, 0, z};
    return pose;
}

TEST(MapMarksTest, PutsPeopleWhereTheyStand) {
    MapMarks marks;
    const std::vector people{person_at(150, 100)};
    const auto placed = marks.place(MapLens{{100, 100}, 0, 100}, {100, 100}, people);
    ASSERT_EQ(placed.size(), 3U);
    EXPECT_EQ(placed[0].kind, MapMark::Kind::Person);
    EXPECT_NEAR(placed[0].place.right, 0.5F, 1e-5F);
    EXPECT_NEAR(placed[0].place.up, 0, 1e-5F);
}

TEST(MapMarksTest, KeepsPeopleBeyondTheMapAtItsRimInTheRightDirection) {
    MapMarks marks;
    const std::vector people{person_at(300, -400)};
    const auto person = marks.place(MapLens{{0, 0}, 0, 100}, {}, people)[0];
    EXPECT_NEAR(std::hypot(person.place.right, person.place.up), MapMarks::kRim, 1e-5F);
    EXPECT_NEAR(person.place.right / person.place.up, 0.75F, 1e-5F);
    EXPECT_FLOAT_EQ(person.size, MapMarks::kDistantSize);
}

TEST(MapMarksTest, SomeoneCrossingTheRimMovesAndShrinksWithoutAJump) {
    MapMarks marks;
    const MapLens lens{{0, 0}, 1.0F, 100};
    const std::vector inside{person_at(91.99F, 0)};
    const std::vector outside{person_at(92.01F, 0)};
    const auto before = marks.place(lens, {}, inside)[0];
    const auto after = marks.place(lens, {}, outside)[0];
    EXPECT_NEAR(after.place.right, before.place.right, 1e-3F);
    EXPECT_NEAR(after.place.up, before.place.up, 1e-3F);
    EXPECT_NEAR(after.size, before.size, 1e-3F);
}

TEST(MapMarksTest, ACrowdIsCutOffButThePlayerStaysOnTop) {
    MapMarks marks;
    const std::vector people(500, person_at(1, 1));
    const auto placed = marks.place(MapLens{{0, 0}, 0, 100}, {}, people, MapLens::Place{});
    EXPECT_EQ(placed.size(), MapMarks::kMaxPeople + 3);
    EXPECT_LE(placed.size_bytes(), 4096U);
    EXPECT_EQ(placed.back().kind, MapMark::Kind::Self);
}

TEST(MapMarksTest, TheRimShowsTheWayToAMarkedPlace) {
    MapMarks marks;
    const auto placed = marks.place(MapLens{{0, 0}, 0, 100}, {}, {}, MapLens::Place{0, 5'000});
    ASSERT_EQ(placed.size(), 3U);
    EXPECT_EQ(placed[1].kind, MapMark::Kind::Marked);
    EXPECT_NEAR(placed[1].place.up, -MapMarks::kRim, 1e-5F);
    EXPECT_FLOAT_EQ(placed[1].size, MapMarks::kMarkedSize) << "as large as nearby";
}

TEST(MapMarksTest, ALargeMapHasSmallMarksAndAWayToCloseIt) {
    const MapMark closing{{0, -1.2F}, 0.1F, MapMark::Kind::Close};
    MapMarks marks{{.size = 0.5F, .closing_mark = closing}};
    const auto placed = marks.place(MapLens{{0, 0}, 0, 1'000}, {500, 0}, {});
    ASSERT_EQ(placed.size(), 3U);
    EXPECT_EQ(placed[1].kind, MapMark::Kind::Close);
    EXPECT_EQ(placed[2].kind, MapMark::Kind::Self);
    EXPECT_NEAR(placed[2].place.right, 0.5F, 1e-5F) << "the map was pulled away from the player";
    EXPECT_FLOAT_EQ(placed[2].size, MapMarks::kSelfSize * 0.5F);
}

TEST(MapMarksTest, ShowsFarLandWaypointsOnTheRimAndZoomMarksBelow) {
    MapMarks marks{{.size = 0.5F,
                    .closing_mark = MapMark{{0, -1.14F}, 0.1F, MapMark::Kind::Close},
                    .zoom_in_mark = MapMark{{0.28F, -1.14F}, 0.1F, MapMark::Kind::ZoomIn},
                    .zoom_out_mark = MapMark{{-0.28F, -1.14F}, 0.1F, MapMark::Kind::ZoomOut}}};
    const std::vector<MapLens::Place> lands{{0.0F, -25'000.0F}, {500.0F, 0.0F}};
    const auto placed = marks.place(MapLens{{0, 0}, 0, 1'000}, {0, 0}, {}, {}, lands);
    EXPECT_LE(placed.size_bytes(), 4096U);
    ASSERT_GE(placed.size(), 7U);
    EXPECT_EQ(placed[0].kind, MapMark::Kind::Land);
    EXPECT_NEAR(placed[0].place.up, MapMarks::kRim, 1e-5F);
    EXPECT_EQ(placed[1].kind, MapMark::Kind::Land);
    EXPECT_NEAR(placed[1].place.right, 0.5F, 1e-5F);
    EXPECT_EQ(placed[3].kind, MapMark::Kind::ZoomOut);
    EXPECT_EQ(placed[4].kind, MapMark::Kind::Close);
    EXPECT_EQ(placed[5].kind, MapMark::Kind::ZoomIn);
}

}  // namespace
}  // namespace vw::client
