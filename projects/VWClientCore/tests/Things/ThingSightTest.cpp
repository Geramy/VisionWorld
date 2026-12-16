#include <VWClientCore/Things/ThingSight.hpp>

#include "../World/Cities.hpp"

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using things::Thing;

/// The player's eyes, at the origin, are 10 m from the north edge of city (3, 4).
const wire::WorldPosition kOrigin = kCities.place(3, 4, {500, 0, 10});

Sightline look(const wire::Vec3& direction) {
    return {Ray{{0, 1.5F, 0}, direction}, RoomPlacement{}};
}

/// `middle` counts from the level of the sea.
CityThing box(std::uint64_t id, const land::CityPlace& city, const avatar::Vector3& middle) {
    const things::CityFrame frame{city};
    const auto place = frame.local(frame.on_ground(middle.x, middle.z, middle.y));
    return {.city = city,
            .thing = {.id = ThingId{id}, .pose = {.place = things::ThingPlace::at(place)}}};
}

TEST(ThingSightTest, FindsTheNearestAlsoInTheNextCity) {
    ThingsMoment things;
    things.own = {box(1, kCities.at(3, 3), {500, 1.5F, 1'000}), box(2, kCities.at(3, 3), {500, 1.5F, 1'020}),
                  box(3, kCities.at(3, 4), {500, 1.5F, 30})};
    const auto north = ThingSight::nearest(look({0, 0, -1}), Scene{kOrigin}, things, 100);
    ASSERT_TRUE(north);
    EXPECT_EQ(north->thing, things.own[1]);
    EXPECT_NEAR(north->metres, 13.5F, 0.01F);
    const auto south = ThingSight::nearest(look({0, 0, 1}), Scene{kOrigin}, things, 100);
    ASSERT_TRUE(south);
    EXPECT_EQ(south->thing, things.own[2]);
    EXPECT_FALSE(ThingSight::nearest(look({1, 0, 0}), Scene{kOrigin}, things, 100));
    EXPECT_FALSE(ThingSight::nearest(look({0, 0, -1}), Scene{kOrigin}, things, 13))
        << "a hill is before it";
}

TEST(ThingSightTest, RetargetsAnExistingRayWhenARemovedObjectNoLongerBlocksIt) {
    const auto ray = look({0, 0, 1});
    const Scene scene{kOrigin};
    ThingsMoment things;
    things.own = {box(1, kCities.at(3, 4), {500, 1.5F, 20}),
                  box(2, kCities.at(3, 4), {500, 1.5F, 30})};
    const auto first = ThingSight::nearest(ray, scene, things, 100);
    ASSERT_TRUE(first);
    EXPECT_EQ(first->thing.thing.id, ThingId{1});
    things.own.erase(things.own.begin());
    const auto next = ThingSight::nearest(ray, scene, things, 100);
    ASSERT_TRUE(next);
    EXPECT_EQ(next->thing.thing.id, ThingId{2});
    things.own.clear();
    EXPECT_FALSE(ThingSight::nearest(ray, scene, things, 100));
}

TEST(ThingSightTest, SeesTheShapeAsItIsTurnedAndSized) {
    auto plank = box(1, kCities.at(3, 4), {500, 1.5F, 20});
    plank.thing.form.size = {4'000, 100, 100};
    ThingsMoment things;
    things.own = {plank};
    const auto beside = look({0.1483F, 0, 0.9889F});
    ASSERT_TRUE(ThingSight::nearest(beside, Scene{kOrigin}, things, 100)) << "1.5 m beside the middle";
    things.own[0].thing.pose.turn = things::ThingTurn::about_up(1.5708F);
    EXPECT_FALSE(ThingSight::nearest(beside, Scene{kOrigin}, things, 100));
    const auto ahead = ThingSight::nearest(look({0, 0, 1}), Scene{kOrigin}, things, 100);
    ASSERT_TRUE(ahead);
    EXPECT_NEAR(ahead->metres, 8.0F, 0.01F);
}

TEST(ThingSightTest, LeavesOutWhatTheServerDoesNotKnowYet) {
    ThingsMoment things;
    things.own = {box(0, kCities.at(3, 4), {500, 1.5F, 20})};
    EXPECT_FALSE(ThingSight::nearest(look({0, 0, 1}), Scene{kOrigin}, things, 100));
}

}  // namespace
}  // namespace vw::client
