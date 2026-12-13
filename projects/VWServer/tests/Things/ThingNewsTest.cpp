#include <VWServer/Things/ThingNews.hpp>

#include <gtest/gtest.h>

#include <algorithm>

namespace vw::server {
namespace {

using things::ThingSquare;

TEST(ThingNewsTest, LooksAroundNearestFirst) {
    const wire::WorldPosition place{0, 0, wire::Vec3{10.0F, 70.0F, 1'020.0F}};

    const auto squares = ThingNews::squares_around(place, 300.0F);

    EXPECT_EQ(squares.front(), (ThingSquare{.city = {.x = 0, .z = 0}, .x = 0, .z = 7}));
    const auto sees = [&](const ThingSquare& square) {
        return std::ranges::find(squares, square) != squares.end();
    };
    EXPECT_TRUE(sees({.city = {.x = -1, .z = 1}, .x = 7, .z = 0}));
    EXPECT_TRUE(sees({.city = {.x = 0, .z = 1}, .x = 0, .z = 2}));
    EXPECT_FALSE(sees({.city = {.x = 0, .z = 1}, .x = 0, .z = 3}));
    EXPECT_FALSE(sees({.city = {.x = -1, .z = 1}, .x = 5, .z = 2})) << "round, not square";
    auto unique = squares;
    std::ranges::sort(unique);
    EXPECT_EQ(std::ranges::adjacent_find(unique), unique.end());
}

}  // namespace
}  // namespace vw::server
