#include <VWClientCore/Movement/WalkingHand.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

std::uint32_t chosen(WalkingHand& hand, const HeldPinches& pinches) {
    const auto pinch = hand.choose(pinches);
    return pinch ? pinch->number : 0;
}

TEST(WalkingHandTest, EitherHandWalks) {
    WalkingHand hand;
    EXPECT_EQ(chosen(hand, {}), 0U);
    EXPECT_EQ(chosen(hand, {.walking = Pinch{1}, .other = {}}), 1U);
    EXPECT_EQ(chosen(hand, {}), 0U);
    EXPECT_EQ(chosen(hand, {.walking = {}, .other = Pinch{2}}), 2U);
}

TEST(WalkingHandTest, TheFirstWalksUntilItLetsGo) {
    WalkingHand hand;
    EXPECT_EQ(chosen(hand, {.walking = {}, .other = Pinch{1}}), 1U);
    EXPECT_EQ(chosen(hand, {.walking = Pinch{2}, .other = Pinch{1}}), 1U);
    EXPECT_EQ(chosen(hand, {.walking = Pinch{2}, .other = {}}), 2U);
    // The other hand pinches anew, and still has to wait.
    EXPECT_EQ(chosen(hand, {.walking = Pinch{2}, .other = Pinch{3}}), 2U);
}

TEST(WalkingHandTest, WhatWasHeldMeanwhileNeverWalks) {
    WalkingHand hand;
    const HeldPinches both{.walking = Pinch{1}, .other = Pinch{2}};
    hand.ignore(both);
    EXPECT_EQ(chosen(hand, both), 0U);
    EXPECT_EQ(chosen(hand, {.walking = Pinch{3}, .other = Pinch{2}}), 3U);
}

}  // namespace
}  // namespace vw::client
