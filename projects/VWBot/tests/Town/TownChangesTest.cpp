#include <VWBot/Town/Carpenter.hpp>
#include <VWBot/Town/TownChanges.hpp>

#include <gtest/gtest.h>

namespace vw::bot {
namespace {

TownPieces two_boxes() {
    TownPieces pieces;
    const Carpenter here{pieces, {10.0F, 0.0F, 10.0F}};
    here.box(Finish::kBoards, {0.0F, 1.0F, 0.0F}, {1.0F, 2.0F, 1.0F});
    here.box(Finish::kTrim, {4.0F, 1.0F, 0.0F}, {1.0F, 2.0F, 1.0F}, Carpenter::about_x(0.4F));
    return pieces;
}

std::vector<things::Thing> standing(const TownPieces& pieces) {
    std::vector<things::Thing> things;
    for (const auto& piece : pieces) {
        things.push_back({.id = ThingId{things.size() + 1}, .form = piece.form, .pose = piece.pose});
    }
    return things;
}

TEST(TownChanges, NothingStandsAtFirst) {
    const auto changes = TownChanges::between(two_boxes(), {});
    EXPECT_EQ(changes.missing.size(), 2U);
    EXPECT_TRUE(changes.extra.empty());
}

TEST(TownChanges, ASecondTimeThereIsNothingToDo) {
    const auto changes = TownChanges::between(two_boxes(), standing(two_boxes()));
    EXPECT_TRUE(changes.missing.empty());
    EXPECT_TRUE(changes.extra.empty());
    EXPECT_EQ(changes.right, 2U);
}

TEST(TownChanges, RoundingIsNoChange) {
    auto there = standing(two_boxes());
    there.front().pose.place.x += 1;
    there.back().pose.turn.x -= 1;
    EXPECT_EQ(TownChanges::between(two_boxes(), there).right, 2U);
}

TEST(TownChanges, WhatStandsTwiceOrIsNotPlannedGoes) {
    auto there = standing(two_boxes());
    there.push_back(there.front());
    there.back().id = ThingId{3};
    there[1].form.color = 0x12'34'56;
    const auto changes = TownChanges::between(two_boxes(), there);
    EXPECT_EQ(changes.right, 1U);
    EXPECT_EQ(changes.missing.size(), 1U);
    EXPECT_EQ(changes.extra.size(), 2U);
}

TEST(TownChanges, WithoutAPlanAllGoes) {
    EXPECT_EQ(TownChanges::between({}, standing(two_boxes())).extra.size(), 2U);
}

}  // namespace
}  // namespace vw::bot
