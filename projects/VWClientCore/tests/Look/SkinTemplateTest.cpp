#include <VWClientCore/Look/SkinTemplate.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

namespace vw::client {
namespace {

using Area = SkinTemplate::Area;
using Place = std::array<float, 2>;

constexpr Area kWhole{0, 0, 1, 1};

/// As SkinCanvas.metal goes through the corners: where a place of `to` comes from.
std::optional<Place> source_of(const std::vector<SkinTemplate::Step>& steps, Place place) {
    std::optional<Place> found;
    for (const auto& step : steps) {
        const auto right = (place[0] - step.to.left) / (step.to.right - step.to.left);
        const auto down = (place[1] - step.to.top) / (step.to.bottom - step.to.top);
        if (right < 0 || right > 1 || down < 0 || down > 1) {
            continue;
        }
        found = {std::lerp(step.from.left, step.from.right, step.is_turned ? down : right),
                 std::lerp(step.from.top, step.from.bottom, step.is_turned ? right : down)};
    }
    return found;
}

/// Near landmarks in the skin of MakeHuman.
constexpr Place kNose{0.876F, 0.515F};
constexpr Place kRightEye{0.838F, 0.48F};
constexpr Place kNavel{0.38F, 0.437F};

TEST(SkinTemplateTest, TheFaceStandsUprightOnTheUpperHalf) {
    const auto nose = source_of(SkinTemplate::from_skin(), {0.5F, 0.25F});
    ASSERT_TRUE(nose);
    EXPECT_NEAR((*nose)[1], kNose[1], 0.01F);
    const auto forehead = source_of(SkinTemplate::from_skin(), {0.5F, 0.05F});
    ASSERT_TRUE(forehead);
    EXPECT_LT((*forehead)[0], (*nose)[0]) << "heads lie on their side in the skin, with the top to the left";
}

TEST(SkinTemplateTest, WhatGoesIntoTheTemplateComesBackToTheSamePlace) {
    const auto into = SkinTemplate::into_cut(kWhole);
    for (const auto& place : {kNose, kRightEye, kNavel}) {
        const auto in_template = source_of(into, place);
        ASSERT_TRUE(in_template);
        const auto back = source_of(SkinTemplate::from_skin(), *in_template);
        ASSERT_TRUE(back);
        EXPECT_NEAR((*back)[0], place[0], 1e-4F);
        EXPECT_NEAR((*back)[1], place[1], 1e-4F);
    }
}

TEST(SkinTemplateTest, APictureOfAFaceOnlyTakesTheUpperHalf) {
    const auto steps = SkinTemplate::into_cut(SkinLayout::kFace);
    const auto middle = source_of(steps, {0.5F, 0.5F});
    ASSERT_TRUE(middle);
    EXPECT_LT((*middle)[1], 0.5F);
    EXPECT_NEAR((*middle)[0], 0.5F, 0.01F);
}

TEST(SkinTemplateTest, ACutComesOutOfAnother) {
    constexpr Area kNarrow{0.25F, 0.25F, 0.5F, 0.5F};
    const auto steps = SkinTemplate::between(kWhole, kNarrow, {0.5F, 0.0F, 1.0F, 0.5F});
    const auto corner = source_of(steps, {0.5F, 0.0F});
    const auto middle = source_of(steps, {0.75F, 0.25F});
    ASSERT_TRUE(corner && middle);
    EXPECT_EQ(*corner, (Place{0.25F, 0.25F}));
    EXPECT_EQ(*middle, (Place{0.375F, 0.375F}));
    EXPECT_TRUE(SkinTemplate::between(kNarrow, {0.6F, 0.6F, 1.0F, 1.0F}, kWhole).empty());
}

TEST(SkinTemplateTest, NoPartOfTheTemplateIsUsedTwice) {
    const auto patches = SkinTemplate::patches();
    const auto ordered = [](const Area& area) {
        return Area{std::min(area.left, area.right), area.top, std::max(area.left, area.right), area.bottom};
    };
    constexpr float kTouching = 1e-5F;
    for (std::size_t i = 0; i < patches.size(); ++i) {
        const auto one = ordered(patches[i].in_template);
        EXPECT_GE(std::min(one.left, one.top), 0.0F);
        EXPECT_LE(std::max(one.right, one.bottom), 1.0F);
        for (std::size_t k = i + 1; k < patches.size(); ++k) {
            const auto other = ordered(patches[k].in_template);
            const bool overlap = std::min(one.right, other.right) - std::max(one.left, other.left) > kTouching &&
                                 std::min(one.bottom, other.bottom) - std::max(one.top, other.top) > kTouching;
            EXPECT_FALSE(overlap) << i << " and " << k;
        }
    }
}

}  // namespace
}  // namespace vw::client
