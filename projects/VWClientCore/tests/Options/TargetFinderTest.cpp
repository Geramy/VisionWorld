#include <VWClientCore/Options/PlaceNameMatch.hpp>
#include <VWClientCore/Options/PlayerDirection.hpp>
#include <VWClientCore/Options/TargetFinder.hpp>

#include "../World/Cities.hpp"

#include <gtest/gtest.h>

#include <numbers>

namespace vw::client {
namespace {

/// Level ground by the sea, with a cliff 50 m to the north and nothing 100 m east.
class Coast : public IGround<Coast> {
private:
    friend IGround<Coast>;

    [[nodiscard]] GroundPoint do_at(float x, float z) const {
        if (x > 100.0F) {
            return {.is_known = false};
        }
        if (x < -20.0F) {
            return {.height = -5.0F};
        }
        return z < -50.0F ? GroundPoint{.height = (-50.0F - z) * 3.0F, .rise_z = -3.0F}
                          : GroundPoint{.height = 0.5F};
    }
    [[nodiscard]] float do_sea_level() const { return 0.0F; }
};

const wire::WorldPosition kOrigin = kCities.place(2, 3, {1000.0F, 0.0F, 100.0F});

/// Looks from 1.7 m above the floor.
Target looking(float x, float y, float z, std::span<const AvatarPose> people = {},
               const RoomPlacement& room = {}) {
    const auto size = std::sqrt(x * x + y * y + z * z);
    const Ray ray{{0.0F, 1.7F, 0.0F}, {x / size, y / size, z / size}};
    const Coast coast;
    return TargetFinder{coast}.find(Sightline{ray, room}, people, Scene{kOrigin});
}

RoomPlacement standing() {
    RoomPlacement room;
    room.set_height(0.5F);
    return room;
}

AvatarPose person(std::uint32_t id, float x, float z) {
    return {.player = static_cast<PlayerId>(id), .offset = {x, 0.5F, z}, .name = "Ada"};
}

TEST(TargetFinderTest, FindsNothingInTheSky) {
    EXPECT_TRUE(looking(0, 4, -1, {}, standing()).abilities.empty());
    EXPECT_TRUE(looking(0, 1, 0, {}, standing()).abilities.empty());
}

TEST(TargetFinderTest, FindsTheGroundWhereThePlayerLooks) {
    const auto target = looking(0, -1.7F, -10, {}, standing());
    ASSERT_EQ(target.abilities, std::vector{Ability::Ground});
    const auto from_origin = offset_between(kOrigin, target.place);
    EXPECT_NEAR(from_origin.x(), 0.0F, 0.05F);
    EXPECT_NEAR(from_origin.z(), -10.0F, 0.05F);
    EXPECT_NEAR(target.metres_away, std::hypot(10.0F, 1.7F), 0.05F);
}

TEST(TargetFinderTest, FindsExactAndSingleErrorPlaceNames) {
    EXPECT_EQ(place_name_distance("lantern shore", "Lantern Shore"), 0);
    EXPECT_EQ(place_name_distance("Lantern Shor", "Lantern Shore"), 1);
    EXPECT_EQ(place_name_distance("Lantern Shone", "Lantern Shore"), 1);
    EXPECT_EQ(place_name_distance("Lantern Shone", "Lantern Shale"), 2);
    EXPECT_EQ(place_name_distance("Harbor", "Arbor"), 1);
    EXPECT_EQ(place_name_distance("Bay", "Day"), 2);
    EXPECT_EQ(place_name_distance("Beacon’s Sure", "Beacon Shore"), 1);
}

TEST(TargetFinderTest, DescribesDirectionsFromThePlayersFacing) {
    const auto half_turn = std::numbers::pi_v<float>;
    EXPECT_EQ(direction_from_player(0, -8, 0), "ahead of");
    EXPECT_EQ(direction_from_player(0, -8, half_turn), "behind");
    EXPECT_EQ(direction_from_player(0, 8, half_turn / 2), "to the left of");
    EXPECT_EQ(direction_from_player(0, -8, half_turn / 2), "to the right of");
}

TEST(TargetFinderTest, KnowsWhichWayTheRoomStands) {
    auto room = standing();
    room.turn_about({}, std::numbers::pi_v<float> / 2);
    room.move_by(30.0F, 5.0F);
    // Ahead in the room is now west in the world.
    const auto from_origin = offset_between(kOrigin, looking(0, -1.7F, -10, {}, room).place);
    EXPECT_NEAR(from_origin.x(), 20.0F, 0.05F);
    EXPECT_NEAR(from_origin.z(), 5.0F, 0.05F);
}

TEST(TargetFinderTest, KnowsWhereNobodyCanStand) {
    EXPECT_TRUE(looking(0, -1.7F, -10, {}, standing()).can_stand);
    EXPECT_FALSE(looking(0, 0, -1, {}, standing()).can_stand) << "a cliff";
    EXPECT_FALSE(looking(-30, -1.7F, 0, {}, standing()).can_stand) << "deep water";
    EXPECT_TRUE(looking(1, -0.001F, 0, {}, standing()).abilities.empty()) << "unknown land";
}

TEST(TargetFinderTest, FindsThePersonBeforeTheGroundBehindThem) {
    const std::vector people{person(7, 0, -20), person(8, 0, -8), person(9, 3, -8)};
    const auto target = looking(0, -0.7F, -8, people, standing());
    ASSERT_EQ(target.abilities, std::vector{Ability::Person});
    EXPECT_EQ(target.player, static_cast<PlayerId>(8));
    EXPECT_EQ(target.name, "Ada");
    EXPECT_NEAR(target.metres_away, 8.0F, 0.1F);
}

TEST(TargetFinderTest, FindsAnOwnedCompanionAndLooksThroughOtherCompanions) {
    std::vector people{person(7, 0, -20), person(8, 0, -8)};
    people[1].companion = CompanionRole::Own;
    const auto owned = looking(0, -0.7F, -8, people, standing());
    EXPECT_EQ(owned.abilities, std::vector{Ability::Companion});
    EXPECT_EQ(owned.player, PlayerId{8});

    people[1].companion = CompanionRole::Other;
    const auto beyond = looking(0, -0.1F, -8, people, standing());
    EXPECT_EQ(beyond.abilities, std::vector{Ability::Person});
    EXPECT_EQ(beyond.player, PlayerId{7});
}

TEST(TargetFinderTest, FindsTheGroundBeforeThePersonBehindIt) {
    const std::vector people{person(7, 0, -20)};
    EXPECT_EQ(looking(0, -1.7F, -3, people, standing()).abilities, std::vector{Ability::Ground});
}

TEST(TargetFinderTest, IsKindToEyesThatAreSlightlyOff) {
    const std::vector people{person(7, 0, -40)};
    EXPECT_EQ(looking(0.8F, -0.5F, -40, people, standing()).abilities, std::vector{Ability::Person});
    EXPECT_NE(looking(4.0F, -0.5F, -40, people, standing()).abilities, std::vector{Ability::Person});
}

TEST(TargetFinderTest, LooksPastSomeoneInThePlayersOwnPlace) {
    const std::vector people{person(7, 0, 0), person(8, 0, -8), person(9, 0.1F, -0.2F)};
    EXPECT_EQ(looking(0, -0.7F, -8, people, standing()).player, static_cast<PlayerId>(8));
    EXPECT_EQ(looking(0, -1.7F, -3, people, standing()).abilities, std::vector{Ability::Ground});
}

TEST(TargetFinderTest, DoesNotFindSomeoneBehindThePlayer) {
    const std::vector people{person(7, 0, 5)};
    EXPECT_NE(looking(0, 0.1F, -1, people, standing()).abilities, std::vector{Ability::Person});
}

}  // namespace
}  // namespace vw::client
