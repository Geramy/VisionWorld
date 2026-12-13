#include <VWPairing/Mode/SteadySighting.hpp>

#include <gtest/gtest.h>

namespace vw::pairing {
namespace {

TEST(SteadySightingTest, SeesGlassesAtOnce) {
    SteadySighting sighting;
    sighting.see(Glasses::Own, 5.0);
    EXPECT_EQ(sighting.glasses(), Glasses::Own);
}

TEST(SteadySightingTest, HidesAShortGap) {
    SteadySighting sighting;
    sighting.see(Glasses::Own, 0.0);
    sighting.advance(60.0);
    sighting.see(Glasses::None, 60.0);
    sighting.advance(60.0 + SteadySighting::kLongestGap - 0.1);
    EXPECT_EQ(sighting.glasses(), Glasses::Own);
    sighting.see(Glasses::Own, 69.95);
    sighting.advance(75.0);
    EXPECT_EQ(sighting.glasses(), Glasses::Own);
}

TEST(SteadySightingTest, GapsDoNotAddUp) {
    SteadySighting sighting;
    for (int i = 0; i < 5; ++i) {
        sighting.see(Glasses::Own, i * 12.0);
        sighting.see(Glasses::None, i * 12.0 + 4.0);
        sighting.advance(i * 12.0 + 11.9);
        EXPECT_EQ(sighting.glasses(), Glasses::Own) << i;
    }
}

TEST(SteadySightingTest, NoticesThatTheGlassesAreGone) {
    SteadySighting sighting;
    sighting.see(Glasses::Own, 0.0);
    sighting.see(Glasses::None, 1.0);
    sighting.advance(1.1 + SteadySighting::kLongestGap);
    EXPECT_EQ(sighting.glasses(), Glasses::None);
}

TEST(SteadySightingTest, OtherGlassesDoNotReplaceTheOwnOnesInAGap) {
    SteadySighting sighting;
    sighting.see(Glasses::Own, 0.0);
    sighting.see(Glasses::Unpaired, 1.0);
    EXPECT_EQ(sighting.glasses(), Glasses::Own);
    sighting.advance(12.0);
    EXPECT_EQ(sighting.glasses(), Glasses::Unpaired);
}

}  // namespace
}  // namespace vw::pairing
