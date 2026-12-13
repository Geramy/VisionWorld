#include <VWShared/Land/CityPlacing.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <vector>

namespace vw::land {
namespace {

using things::CityFrame;

wire::WorldPosition towards(const globe::Vector& direction) {
    return position_of(globe::Place::above(direction.normalized(), 40.0));
}

/// In the middle of a continent, on a pole and beside it.
const std::vector kPlaces{towards({0.3, 0.5, -0.7}), towards({0, 1, 0}), towards({1e-4, -1, 2e-4})};

TEST(CityPlacingTest, TheFirstCityLooksNorthWithItsFounderInTheMiddle) {
    for (const auto& here : kPlaces) {
        const auto city = CityPlacing::offer(here, {});
        ASSERT_TRUE(city);
        EXPECT_TRUE(city->is_valid());
        const auto tile = CityFrame{*city}.tile_under(here);
        ASSERT_TRUE(tile);
        EXPECT_NEAR(tile->x, 32, 1);
        EXPECT_NEAR(tile->z, 32, 1);
        EXPECT_LT(globe::LocalFrame::facing_north(place_of(here)).back().dot(city->frame().back()) - 1.0, 1e-9);
        EXPECT_NEAR(city->middle.height(), 0.0, 1e-4);
    }
}

TEST(CityPlacingTest, NeighboursCloseUp) {
    for (const auto& here : kPlaces) {
        std::vector cities{*CityPlacing::offer(here, {})};
        const CityFrame first{cities.front()};
        // All around the first one.
        for (const auto& [x, z] : {std::pair{1'100.0F, 700.0F}, {-90.0F, 10.0F}, {500.0F, 1'500.0F}, {500.0F, -600.0F},
                                   {1'800.0F, 1'800.0F}, {-30.0F, -30.0F}, {1'030.0F, -5.0F}, {-700.0F, 1'400.0F}}) {
            const auto there = first.on_ground(x, z, 200.0F);
            const auto next = CityPlacing::offer(there, cities);
            ASSERT_TRUE(next) << x << ", " << z;
            EXPECT_TRUE(CityFrame{*next}.tile_under(there));
            cities.push_back(*next);
        }
        // Nothing lies between them: a millimetre beside a border, exactly one has the place.
        for (auto at = -100; at < 1'100; at += 3) {
            for (const auto across : {-0.02F, -0.001F, 0.001F, 0.02F}) {
                const auto place = first.on_ground(1'024.0F + across, static_cast<float>(at) + 0.5F);
                EXPECT_EQ(std::ranges::count_if(cities, [&](const auto& city) {
                    return CityFrame{city}.tile_under(place).has_value();
                }), 1) << across << " m beside the border, at " << at;
            }
        }
    }
}

TEST(CityPlacingTest, NobodyBuildsOnTheGroundOfAnother) {
    const auto here = kPlaces.front();
    const std::vector cities{*CityPlacing::offer(here, {})};
    EXPECT_FALSE(CityPlacing::offer(here, cities));
    EXPECT_FALSE(CityPlacing::offer(moved_by(here, {500, 0, 0}), cities));
    const auto far = CityPlacing::offer(moved_by(here, {1'600, 0, 5'000}), cities);
    ASSERT_TRUE(far);
    EXPECT_TRUE(CityPlacing::is_free(*far, cities));
    EXPECT_FALSE(CityPlacing::is_free(CityPlace::facing_north(moved_by(here, {900, 0, 900})), cities));
}

TEST(CityPlacingTest, ANewCityFindsRoomBetweenTwoThatAreTurned) {
    const auto here = kPlaces.front();
    const auto turned = CityPlace::in(globe::LocalFrame::facing(
        place_of(moved_by(here, {2'400, 0, 0})), globe::LocalFrame::facing_north(place_of(here)).turn_to({1, 0, -1})));
    const std::vector cities{CityPlace::facing_north(here), turned};
    ASSERT_TRUE(CityPlacing::is_free(cities[0], {{turned}}));
    for (auto east = 520.0F; east < 1'700.0F; east += 40.0F) {
        const auto place = moved_by(here, {east, 0, 0});
        const auto offered = CityPlacing::offer(place, cities);
        if (offered) {
            EXPECT_TRUE(CityPlacing::is_free(*offered, cities));
        }
    }
}

}  // namespace
}  // namespace vw::land
