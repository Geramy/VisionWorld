#include <VWClientCore/Options/HoldMeaning.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

const Target kPerson{.abilities = {Ability::Person}};
const Target kGround{.abilities = {Ability::Ground}};

TEST(HoldMeaningTest, OneHandWalksAndTheOtherOpensOptionsAtAnyDistance) {
    for (const auto metres : {0.5F, 500.0F}) {
        for (const auto& target : {kPerson, kGround}) {
            EXPECT_EQ(meaning_of_hold(PinchUse::Moves, target, metres), HoldMeaning::Walk);
            EXPECT_EQ(meaning_of_hold(PinchUse::Clicks, target, metres), HoldMeaning::Options);
        }
    }
}

TEST(HoldMeaningTest, WithOneHandOnlyTheDistanceDecides) {
    constexpr auto kEither = PinchUse::Either;
    EXPECT_EQ(meaning_of_hold(kEither, kPerson, kNearPersonMetres), HoldMeaning::Options);
    EXPECT_EQ(meaning_of_hold(kEither, kPerson, kNearPersonMetres + 0.1F), HoldMeaning::Walk);
    EXPECT_EQ(meaning_of_hold(kEither, kGround, kNearGroundMetres), HoldMeaning::Options);
    EXPECT_EQ(meaning_of_hold(kEither, kGround, kNearGroundMetres + 0.1F), HoldMeaning::Walk);
    EXPECT_EQ(meaning_of_hold(kEither, {}, 0.0F), HoldMeaning::Walk) << "the horizon";
}

}  // namespace
}  // namespace vw::client
