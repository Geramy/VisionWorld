#include <VWServer/Servers/ServerMap.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

namespace vw::server {
namespace {

const auto kMiddle = position_of(globe::Place::above({0.6, 0.0, -0.8}, 50.0));

wire::WorldPosition from_middle(float x, float y, float z) { return moved_by(kMiddle, {x, y, z}); }

TEST(ServerMapTest, AllLandBelongsToTheMainServerUnlessGivenAway) {
    EXPECT_EQ(ServerMap{}.server_of(kMiddle), ServerMap::kMain);
    const ServerMap map{{{kMiddle, 2'000.0F, 3}}};
    EXPECT_EQ(map.server_of(kMiddle), 3);
    EXPECT_EQ(map.server_of(from_middle(1'999.0F, 0, 0)), 3);
    EXPECT_EQ(map.server_of(from_middle(0, 0, -2'001.0F)), ServerMap::kMain);
    EXPECT_EQ(map.server_of(position_of(globe::Place::above({-0.6, 0.0, 0.8}, 50.0))), ServerMap::kMain)
        << "the other side of the planet";
}

TEST(ServerMapTest, TheAirAboveBelongsToTheLand) {
    const ServerMap map{{{kMiddle, 2'000.0F, 3}}};
    EXPECT_EQ(map.server_of(from_middle(10.0F, 9'000.0F, 0)), 3);
}

TEST(ServerMapTest, OnePlaceHasOneServer) {
    const ServerMap map{{{kMiddle, 500.0F, 3}, {from_middle(600.0F, 0, 0), 500.0F, 4}}};
    EXPECT_EQ(map.server_of(from_middle(300.0F, 0, 0)), 3);
    EXPECT_EQ(map.server_of(from_middle(550.0F, 0, 0)), 4);
}

}  // namespace
}  // namespace vw::server
