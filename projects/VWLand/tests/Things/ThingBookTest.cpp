#include <VWLand/Things/ThingBook.hpp>

#include <gtest/gtest.h>

namespace vw::land {
namespace {

constexpr AreaId kCity{5};

PlacedThing box(std::uint64_t id, float x, float z) {
    return {.thing = {.id = ThingId{id}, .pose = {.place = things::ThingPlace::at({x, 0, z})}},
            .city = kCity};
}

TEST(ThingBookTest, FindsThingsByWhereTheyStand) {
    ThingBook book;
    book.apply({.put = {box(1, 1, 1), box(2, 31.9F, 1), box(3, 32, 1), box(4, 1'023, 1'023)},
                .gone = {}});

    EXPECT_EQ(book.cells_of(kCity).size(), 3U);
    EXPECT_EQ(book.cell_at(kCity, {0, 0}).things, (std::vector{ThingId{1}, ThingId{2}}));
    EXPECT_EQ(book.cell_at(kCity, {0, 0}).triangles, 24U);
    EXPECT_EQ(book.cell_at(kCity, {1, 0}).things, (std::vector{ThingId{3}}));
    EXPECT_EQ(book.cell_at(kCity, {31, 31}).things, (std::vector{ThingId{4}}));
    EXPECT_TRUE(book.cells_of(AreaId{6}).empty());
}

TEST(ThingBookTest, FollowsWhatMovesAndForgetsWhatGoes) {
    ThingBook book;
    book.apply({.put = {box(1, 1, 1), box(2, 2, 2)}, .gone = {}});

    book.apply({.put = {box(1, 100, 100)}, .gone = {}});
    EXPECT_EQ(book.cell_at(kCity, {0, 0}).things, (std::vector{ThingId{2}}));
    EXPECT_EQ(book.cell_at(kCity, {3, 3}).things, (std::vector{ThingId{1}}));

    book.apply({.put = {}, .gone = {ThingId{1}, ThingId{2}, ThingId{3}}});
    EXPECT_EQ(book.things().size(), 0U);
    EXPECT_TRUE(book.cells_of(kCity).empty());
}

}  // namespace
}  // namespace vw::land
