#include "../Ownership/LandTown.hpp"

#include <VWServer/Things/ThingNews.hpp>

#include <algorithm>

namespace vw::server {
namespace {

using things::ThingSquare;

using ThingNewsTest = LandTown;

TEST_F(ThingNewsTest, LooksAroundInClaimedCitiesNearestFirst) {
    for (const auto peer : {kAnn, kBob, kCat}) {
        ASSERT_TRUE(enter(peer));
    }
    claim(kAnn, kCities.at(3, 3));
    claim(kBob, kCities.at(2, 4));
    claim(kCat, kCities.at(3, 4));
    const auto place = kCities.place(3, 3, {10.0F, 70.0F, 1'020.0F});

    const auto squares = ThingNews::squares_around(place, 300.0F, desk_->books().land);

    const auto sees = [&](std::int32_t column, std::int32_t row, std::int32_t x, std::int32_t z) {
        const ThingSquare square{.city = kCities.at(column, row), .x = x, .z = z};
        return std::ranges::find(squares, square) != squares.end();
    };
    ASSERT_FALSE(squares.empty());
    EXPECT_EQ(squares.front(), (ThingSquare{.city = kCities.at(3, 3), .x = 0, .z = 7}));
    EXPECT_TRUE(sees(2, 4, 7, 0));
    EXPECT_TRUE(sees(3, 4, 0, 2));
    EXPECT_FALSE(sees(3, 4, 0, 3));
    EXPECT_FALSE(sees(2, 4, 5, 2)) << "round, not square";
    EXPECT_FALSE(sees(2, 3, 7, 7)) << "nobody builds on free ground";
    auto unique = squares;
    std::ranges::sort(unique);
    EXPECT_EQ(std::ranges::adjacent_find(unique), unique.end());
}

}  // namespace
}  // namespace vw::server
