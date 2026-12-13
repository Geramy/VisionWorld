#include <VWScanCore/Pack/PlaceBoard.hpp>

#include <gtest/gtest.h>

#include <random>
#include <vector>

namespace vw::scan {
namespace {

bool meet(const PictureSpot& a, const PictureSpot& b) {
    return a.page == b.page && a.x < b.x + b.width && b.x < a.x + a.width && a.y < b.y + b.height &&
           b.y < a.y + a.height;
}

TEST(PlaceBoardTest, FourSmallOnesShareAPage) {
    const std::vector<PictureWish> wishes(4, {.width = 128, .height = 128});
    const auto layout = PlaceBoard::lay_out(wishes);
    EXPECT_EQ(layout.pages, std::vector<std::uint32_t>{256});
    EXPECT_NEAR(layout.used_share(), 0.879, 0.001);
}

TEST(PlaceBoardTest, WhatRepeatsOrIsAloneHasItsOwnPage) {
    const std::vector<PictureWish> wishes{{.width = 128, .height = 128, .repeats = true}, {.width = 64, .height = 64}};
    const auto layout = PlaceBoard::lay_out(wishes);
    EXPECT_EQ(layout.pages, (std::vector<std::uint32_t>{128, 128}));
    EXPECT_TRUE(layout.spots[0].is_whole);
    EXPECT_TRUE(layout.spots[1].is_whole);
    EXPECT_EQ(layout.spots[1].width, 128U);
    EXPECT_EQ(layout.spots[1].edge_x(), 0U);
}

TEST(PlaceBoardTest, NothingNeedsNoPage) {
    EXPECT_TRUE(PlaceBoard::lay_out({}).pages.empty());
    EXPECT_EQ(PlaceBoard::lay_out({}).used_share(), 0);
}

TEST(PlaceBoardTest, AnyMixIsKeptApartAndFillsItsPages) {
    std::mt19937 random(5);
    double used = 0;
    for (int round = 0; round < 300; ++round) {
        std::vector<PictureWish> wishes(8 + random() % 60);
        for (auto& wish : wishes) {
            wish.width = 64U << (random() % 4);
            wish.height = random() % 3 == 0 ? 64U << (random() % 4) : wish.width;
        }
        const auto layout = PlaceBoard::lay_out(wishes);
        for (std::size_t i = 0; i < wishes.size(); ++i) {
            const auto& spot = layout.spots[i];
            ASSERT_EQ(spot.x % spot.width, 0U);
            ASSERT_EQ(spot.y % spot.height, 0U);
            ASSERT_LE(spot.x + spot.width, layout.pages[spot.page]);
            ASSERT_LE(spot.y + spot.height, layout.pages[spot.page]);
            for (std::size_t other = 0; other < i; ++other) {
                ASSERT_FALSE(meet(spot, layout.spots[other]));
            }
        }
        EXPECT_GT(layout.used_share(), 0.5) << round;
        used += layout.used_share();
    }
    EXPECT_GT(used / 300, 0.8);
}

}  // namespace
}  // namespace vw::scan
