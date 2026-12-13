#include <VWScanCore/Pack/PackMaker.hpp>

#include "TestPack.hpp"

#include <gtest/gtest.h>

#include <algorithm>

namespace vw::scan {
namespace {

using Color = std::array<std::uint8_t, 4>;
using Solidity = ModelPack::Solidity;

/// What is at a share of a picture, read like the graphics chip would.
Color at(const ModelPack& pack, const ModelPack::Place& place, float x, float y) {
    const auto& page = pack.pages[place.page].sizes.front();
    const auto spot = [&](std::size_t axis, float share) {
        const float in_page = (place.corner[axis] + share * place.size[axis]) / 65535.0F;
        return std::min(static_cast<std::uint32_t>(in_page * static_cast<float>(page.width)), page.width - 1);
    };
    return page.points[std::size_t{spot(1, y)} * page.width + spot(0, x)];
}

TEST(PackMakerTest, SixteenSmallThingsShareOnePicture) {
    auto model = squares(16, 0.1F);
    const auto pack = PackMaker::make(model, plain(16, 512));
    ASSERT_EQ(pack.pages.size(), 1U);
    EXPECT_EQ(pack.pages[0].sizes.front().width, 1024U);
    EXPECT_GT(pack.used_share, 0.85);
    for (std::size_t i = 0; i < 16; ++i) {
        for (const float x : {0.001F, 0.5F, 0.999F}) {
            EXPECT_EQ(at(pack, pack.materials[i].color, x, 1 - x), (Color{static_cast<std::uint8_t>(10 * i + 5), 90, 0, 255}));
        }
    }
}

TEST(PackMakerTest, SeveralThingsShareOnePage) {
    auto bench = squares(2, 0.1F);
    auto lamp = squares(1, 0.1F);
    auto wall = squares(1, 2.0F);
    const std::vector<PackMaker::Thing> things{{bench, plain(2, 256)}, {lamp, plain(1, 256)}, {wall, plain(1, 2000)}};
    const auto packs = PackMaker::make_shared(things);
    ASSERT_EQ(packs.size(), 3U);
    ASSERT_EQ(packs[0].pages.size(), 1U);
    ASSERT_EQ(packs[1].pages.size(), 1U);
    EXPECT_EQ(packs[0].pages[0].sizes[0].points, packs[1].pages[0].sizes[0].points);
    EXPECT_NE(packs[0].materials[0].color.corner, packs[1].materials[0].color.corner);
    EXPECT_EQ(packs[2].pages[0].sizes[0].width, 1024U);
    EXPECT_EQ(at(packs[1], packs[1].materials[0].color, 0.5F, 0.5F), (Color{5, 90, 0, 255}));
}

TEST(PackMakerTest, MakesNothingFinerThanCanBeSeenOrThanItWas) {
    auto small = squares(1, 0.05F);
    EXPECT_EQ(PackMaker::make(small, plain(1, 1024)).pages[0].sizes.front().width, 128U);
    auto coarse = squares(1, 5.0F);
    EXPECT_EQ(PackMaker::make(coarse, plain(1, 200)).pages[0].sizes.front().width, 256U);
    auto large = squares(1, 5.0F);
    EXPECT_EQ(PackMaker::make(large, plain(1, 4096)).pages[0].sizes.front().width, 1024U);
}

TEST(PackMakerTest, CutsToWhatIsUsedAndMovesThePlaces) {
    auto model = squares(1, 1.0F, 1.25F, 1.5F);
    auto pictures = plain(1, 400);
    for (std::size_t y = 100; y < 200; ++y) {
        for (std::size_t x = 100; x < 200; ++x) {
            pictures[0].points[y * 400 + x] = {0, 0, 200, 255};
        }
    }
    const auto pack = PackMaker::make(model, pictures);
    EXPECT_EQ(pack.pages[0].sizes.front().width, 128U);
    EXPECT_TRUE(std::ranges::all_of(pack.pages[0].sizes.front().points, [](const Color& c) { return c[2] == 200; }));
    EXPECT_EQ(model.levels[0].picture_places[0], (std::array{0.0F, 1.0F}));
    EXPECT_EQ(model.levels[0].picture_places[2], (std::array{1.0F, 0.0F}));
}

TEST(PackMakerTest, WhatRepeatsStaysAloneAndWhole) {
    auto model = squares(3, 0.3F);
    for (std::size_t i = 0; i < 4; ++i) {
        model.levels[0].picture_places[i][0] *= 3.0F;
    }
    const auto pack = PackMaker::make(model, plain(3, 64));
    EXPECT_EQ(pack.materials[0].color.size[0], ModelPack::Place::kWhole);
    EXPECT_NE(pack.materials[1].color.page, pack.materials[0].color.page);
    EXPECT_EQ(model.levels[0].picture_places[1][0], 3.0F);
}

TEST(PackMakerTest, EqualPicturesAreStoredOnce) {
    auto model = squares(4, 0.1F);
    for (auto& material : model.materials) {
        material.color_picture = 0;
    }
    const auto pack = PackMaker::make(model, plain(1, 512));
    EXPECT_EQ(pack.pages.size(), 1U);
    EXPECT_EQ(pack.materials[0].color, pack.materials[3].color);
}

TEST(PackMakerTest, MixesRoughnessShadeAndMetal) {
    auto model = squares(1, 0.1F);
    model.materials[0] = {.metal = 1.0F, .surface_picture = 0, .shade_picture = 1};
    const std::vector<Pixels> pictures{{2, 2, std::vector(4, Color{9, 60, 30, 255})}, {1, 1, {{120, 8, 8, 255}}}};
    const auto pack = PackMaker::make(model, pictures);
    ASSERT_EQ(pack.pages.size(), 1U);
    EXPECT_FALSE(pack.pages[0].is_color);
    EXPECT_EQ(at(pack, pack.materials[0].mixed, 0.5F, 0.5F), (Color{60, 120, 30, 255}));
    EXPECT_EQ(pack.materials[0].color.page, ModelPack::Place::kNone);
    EXPECT_EQ(pack.materials[0].metal, 1.0F);
}

TEST(PackMakerTest, DrawsAsSolidAsItCan) {
    const auto solidity = [](std::uint8_t least, float tint) {
        auto model = squares(1, 0.1F);
        model.materials[0].is_see_through = true;
        model.materials[0].color[3] = tint;
        auto pictures = plain(1, 64);
        pictures[0].points[100][3] = least;
        return PackMaker::make(model, pictures).materials[0].solidity;
    };
    EXPECT_EQ(solidity(255, 1.0F), Solidity::kSolid);
    EXPECT_EQ(solidity(0, 1.0F), Solidity::kCut);
    EXPECT_EQ(solidity(100, 1.0F), Solidity::kSeeThrough);
    EXPECT_EQ(solidity(255, 0.5F), Solidity::kSeeThrough);
}

TEST(PackMakerTest, CopesWithPicturesThatCouldNotBeRead) {
    auto model = squares(2, 0.1F);
    model.materials[1].surface_picture = 1;
    model.materials[1].metal = 1.0F;
    const auto pack = PackMaker::make(model, std::vector<Pixels>(2));
    EXPECT_TRUE(pack.pages.empty());
    EXPECT_EQ(pack.materials[1].metal, 0.0F);
}

}  // namespace
}  // namespace vw::scan
