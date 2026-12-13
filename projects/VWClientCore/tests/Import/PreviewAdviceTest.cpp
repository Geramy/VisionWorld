#include <VWClientCore/Import/PreviewAdvice.hpp>
#include <VWClientCore/Import/UnitGuess.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

PreviewFacts long_thing(float units) {
    return {.high = {units, units / 2, units / 4}};
}

TEST(UnitGuessTest, TakesTheOneThatMakesAUsualSize) {
    EXPECT_EQ(UnitGuess::of(1.8F).name, "metres");
    EXPECT_EQ(UnitGuess::of(90.0F).name, "centimetres");
    EXPECT_EQ(UnitGuess::of(1800.0F).name, "millimetres");
}

TEST(PreviewAdviceTest, SaysNothingAboutAGoodThing) {
    EXPECT_TRUE(PreviewAdvice::on(long_thing(2.0F), 1.0F).empty());
}

TEST(PreviewAdviceTest, OffersTheUnitThatWasMeant) {
    const auto advice = PreviewAdvice::on(long_thing(900.0F), 1.0F);
    ASSERT_EQ(advice.size(), 1U);
    EXPECT_EQ(advice[0].cure, "It is in millimetres");
    EXPECT_FLOAT_EQ(advice[0].scale, 0.001F);
    EXPECT_FLOAT_EQ(PreviewAdvice::first_scale(long_thing(900.0F)), 0.001F);
    EXPECT_FLOAT_EQ(PreviewAdvice::first_scale(long_thing(3.0F)), 1.0F);
    const auto after = PreviewAdvice::on(long_thing(900.0F), advice[0].scale);
    ASSERT_EQ(after.size(), 1U) << "it says what was chosen";
    EXPECT_TRUE(after[0].cure.empty());
}

TEST(PreviewAdviceTest, NamesWhatIsMissingOrHeavy) {
    auto facts = long_thing(1.0F);
    facts.triangles = PreviewAdvice::kMostTriangles + 1;
    facts.missing_pictures = 2;
    facts.has_skeleton = true;
    const auto advice = PreviewAdvice::on(facts, 1.0F);
    EXPECT_EQ(advice.size(), 3U);
    for (const auto& one : advice) {
        EXPECT_FALSE(one.words.empty());
        EXPECT_TRUE(one.cure.empty());
    }
}

}  // namespace
}  // namespace vw::client
